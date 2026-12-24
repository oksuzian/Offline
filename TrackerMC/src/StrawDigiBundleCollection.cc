// Containerize StrawDigiBundles, with a extra functionality for resolving
// situations where multiple digis have overlapping digitization windows
//
// Ed Callaghan, 2023

#include "Offline/TrackerMC/inc/StrawDigiBundleCollection.hh"

namespace mu2e{
  // forward size query to underlying container
  size_t StrawDigiBundleCollection::size() const{
    auto rv = _bundles.size();
    return rv;
  }

  // forward iterator access to underlying bundles
  SDBC_iterator StrawDigiBundleCollection::begin(){
    auto rv = _bundles.begin();
    return rv;
  }

  SDBC_const_iterator StrawDigiBundleCollection::begin() const{
    auto rv = _bundles.begin();
    return rv;
  }

  SDBC_iterator StrawDigiBundleCollection::end(){
    auto rv = _bundles.end();
    return rv;
  }

  SDBC_const_iterator StrawDigiBundleCollection::end() const{
    auto rv = _bundles.end();
    return rv;
  }

  // forward lookups to underlying container
  StrawDigiBundle& StrawDigiBundleCollection::operator[](size_t i){
    auto& rv = _bundles[i];
    return rv;
  }

  const StrawDigiBundle& StrawDigiBundleCollection::operator[](size_t i) const{
    const auto& rv = _bundles[i];
    return rv;
  }

  // convenience methods for accepting new StrawDigiBundles
  // from different source situations
  void StrawDigiBundleCollection::Append(const StrawDigiCollection& digis,
                                         const StrawDigiADCWaveformCollection& adcss,
                                         const StrawDigiMCCollection& mcs){
      if ((digis.size() != adcss.size()) || (digis.size() != mcs.size())){
        std::string msg = "Attempting to append unsynchronized StrawDigi triplets: lengths = " + std::to_string(digis.size()) + ", " + std::to_string(adcss.size()) + ", " + std::to_string(mcs.size());
        throw cet::exception("TRIPLET SIZE MISMATCH") << msg << std::endl;
      }
      for (size_t i = 0 ; i < digis.size() ; i++){
        auto digi = digis.at(i);
        auto adcs = adcss.at(i);
        auto mc   = mcs.at(i);
        _bundles.emplace_back(digi, adcs, mc);
      }
  }

  void StrawDigiBundleCollection::Append(const StrawDigiCollection& digis,
                                         const StrawDigiADCWaveformCollection& adcss){
      if (digis.size() != adcss.size()){
        std::string msg = "Attempting to append unsynchronized StrawDigi doublets: lengths = " + std::to_string(digis.size()) + ", " + std::to_string(adcss.size());
        throw cet::exception("DOUBLET SIZE MISMATCH") << msg << std::endl;
      }
      for (size_t i = 0 ; i < digis.size() ; i++){
        const auto& digi = digis.at(i);
        const auto& adcs = adcss.at(i);
        StrawDigiBundle bundle(digi, adcs);
        _bundles.emplace_back(digi, adcs);
        continue;
      }
  }

  // convenience methods for accepting new StrawDigiBundles
  // from different source situations
  void StrawDigiBundleCollection::Append(const StrawDigiBundle bundle){
    _bundles.push_back(bundle);
  }

  // utility functions
  void StrawDigiBundleCollection::FillStrawDigis(StrawDigiCollection& rv){
    rv.resize(this->size());
    for (size_t i = 0 ; i < this->size() ; i++){
      rv[i] = _bundles.at(i).GetStrawDigi();
    }
  }

  void StrawDigiBundleCollection::FillStrawDigiADCWaveforms(StrawDigiADCWaveformCollection& rv){
    rv.resize(this->size());
    for (size_t i = 0 ; i < this->size() ; i++){
      rv[i] = _bundles.at(i).GetStrawDigiADCWaveform();
    }
  }

  void StrawDigiBundleCollection::FillStrawDigiMCs(StrawDigiMCCollection& rv){
    rv.resize(this->size());
    for (size_t i = 0 ; i < this->size() ; i++){
      rv[i] = _bundles.at(i).GetStrawDigiMC();
    }
  }

  StrawDigiBundleCollection StrawDigiBundleCollection::operator+= (const StrawDigiBundleCollection& other){
    for (auto bundle: other){
      _bundles.push_back(bundle);
    }
    return (*this);
  }

  // accessors, as objects
  StrawDigiCollection StrawDigiBundleCollection::GetStrawDigis(){
    StrawDigiCollection rv;
    this->FillStrawDigis(rv);
    return rv;
  }

  StrawDigiADCWaveformCollection StrawDigiBundleCollection::GetStrawDigiADCWaveforms(){
    StrawDigiADCWaveformCollection rv;
    this->FillStrawDigiADCWaveforms(rv);
    return rv;
  }

  StrawDigiMCCollection StrawDigiBundleCollection::GetStrawDigiMCs(){
    StrawDigiMCCollection rv;
    this->FillStrawDigiMCs(rv);
    return rv;
  }

  // accessors, as pointers
  std::unique_ptr<StrawDigiCollection> StrawDigiBundleCollection::GetStrawDigiPtrs(){
    auto rv = std::make_unique<StrawDigiCollection>();
    this->FillStrawDigis(*rv);
    return rv;
  }

  std::unique_ptr<StrawDigiADCWaveformCollection> StrawDigiBundleCollection::GetStrawDigiADCWaveformPtrs(){
    auto rv = std::make_unique<StrawDigiADCWaveformCollection>();
    this->FillStrawDigiADCWaveforms(*rv);
    return rv;
  }

  std::unique_ptr<StrawDigiMCCollection> StrawDigiBundleCollection::GetStrawDigiMCPtrs(){
    auto rv = std::make_unique<StrawDigiMCCollection>();
    this->FillStrawDigiMCs(*rv);
    return rv;
  }

  // auxiliary comparison to facilitate time-sorting
  bool compare_times(const StrawDigiBundle* lhs, const StrawDigiBundle* rhs){
    bool rv = (lhs->time() < rhs->time());
    return rv;
  }

  void StrawDigiBundleCollection::ResolveCollisions(const StrawElectronics& conditions, StrawDigiBundleCollection& rv){
    // identify overlapping digis: this is a 3 step process
    // first, partition bundles according to StrawId
    std::map<StrawId, StrawDigiBundleCollection> unsorted_map;
    for (const auto& bundle: (*this)){
      const auto& digi = bundle.GetStrawDigi();
      StrawId id = digi.strawId();
      unsorted_map[id].Append(bundle);
    }

    // next, sort all subsets via time
    // we shamefully and begrudgingly do this indirectly via bare pointers
    std::map<StrawId, StrawDigiBundleCollection> bundles_map;
    for (const auto& pair: unsorted_map){
      const auto& id = pair.first;
      auto& bundles = pair.second;
      std::vector<StrawDigiBundle*> sortable(bundles.size());
      for (size_t i = 0 ; i < bundles.size() ; i++){
        sortable[i] = const_cast<StrawDigiBundle*>(&bundles[i]);
      }
      std::sort(sortable.begin(), sortable.end(), compare_times);
      StrawDigiBundleCollection sorted;
      for (size_t i = 0 ; i < bundles.size() ; i++){
        sorted.Append(*sortable[i]);
      }
      bundles_map.emplace(id, sorted);
    }

    // finally, resolve each digi and those which start in its dead time into
    // one. The dead time restarts only at a digi which is kept, as it does
    // when simulated signals are digitized
    const double window = conditions.deadTimeDigital() / conditions.tdcLSB();
    for (const auto& pair: bundles_map){
      const auto& bundles = pair.second;
      size_t i = 0;
      while (i < bundles.size()){
        const double ready = bundles[i].time() + window;
        StrawDigiBundleCollection collided;
        do {
          collided.Append(bundles[i++]);
        } while (i < bundles.size() && bundles[i].time() < ready);
        this->ResolveCollision(collided, rv);
      }
    }
  }

  void StrawDigiBundleCollection::ResolveCollision(StrawDigiBundleCollection& collided, StrawDigiBundleCollection& rv){
    auto first = collided[0];
    // mark a simulated digi which hides an external one. An external digi stays
    // as it is, because it has no MC information that a reader could follow
    DigiProvenance::enum_type provenance = first.GetStrawDigiMC().provenance();
    if (provenance == DigiProvenance::Simulation){
      for (const auto& bundle: collided){
        if (bundle.GetStrawDigiMC().provenance() == DigiProvenance::External){
          provenance = DigiProvenance::Mixed;
        }
      }
    }
    auto mc = StrawDigiMC(first.GetStrawDigiMC(), provenance);
    auto updated = StrawDigiBundle(first.GetStrawDigi(), first.GetStrawDigiADCWaveform(), mc);
    rv.Append(updated);
  }
}
