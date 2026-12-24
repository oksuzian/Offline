#include "Offline/Validation/inc/ValSTMWaveformDigi.hh"
#include "Offline/DataProducts/inc/StrawEnd.hh"
#include <algorithm>

int mu2e::ValSTMWaveformDigi::declare(const art::TFileDirectory& tfs) {
  _hVer = tfs.make<TH1D>("Ver", "Version Number", 101, -0.5, 100.0);
  _hNwf = tfs.make<TH1D>("Nwf", "N Waveform", 11, -0.5, 10.5);
  _hlen = tfs.make<TH1D>("len", "len", 100, 0.0, 5000.0);
  // waveforms without zero suppression can cover a whole off-spill event
  _hlenAll = tfs.make<TH1D>("lenAll", "len", 100, 0.0, 50000.0);
  _hadc = tfs.make<TH1D>("ADC", "ADC", 100, -10000.0, 2000.0);
  _hamax = tfs.make<TH1D>("ADCmax", "ADCmax", 100, 0.0, 10000.0);

  return 0;
}

int mu2e::ValSTMWaveformDigi::fill(
    const mu2e::STMWaveformDigiCollection& coll, art::Event const& event) {
  // increment this by 1 any time the defnitions of the histograms or the
  // histogram contents change, and will not match previous versions
  _hVer->Fill(1.0);

  _hNwf->Fill(coll.size());
  for (auto wf : coll) {
    auto const& adcs = wf.adcs();
    _hlen->Fill(adcs.size());
    _hlenAll->Fill(adcs.size());
    int max = 0;
    for (auto const a : adcs) {
      max = std::max(max, adcs[0] - a);  // the pulses go down
      _hadc->Fill(a);
    }
    _hamax->Fill(max);  // pulse height as pedestal minus lowest ADC
  }
  return 0;
}

int mu2e::ValSTMWaveformDigi::fill(
    const mu2e::STMWaveformDigiCollectionMap& map, art::Event const& event) {
  // increment this by 1 any time the defnitions of the histograms or the
  // histogram contents change, and will not match previous versions
  _hVer->Fill(1.0);

  // for STM data, each art::Event contains many mu2e events (EWTs) and so we
  // are storing them in a map
  for (auto& mu2e_evt : map) {
    const auto& coll = mu2e_evt.second;
    fill(coll, event);
  }
  return 0;
}
