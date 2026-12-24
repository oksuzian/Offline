// Ed Callaghan
// art tool to prescale KalSeeds via a lookup-table on the tracker exit azimuthal coordinate
// September 2024

#include "Offline/Blinding/inc/TrackerExitAzimuthLookupKalSeedPrescaleTool.hh"

namespace mu2e{
  TrackerExitAzimuthLookupKalSeedPrescaleTool::TrackerExitAzimuthLookupKalSeedPrescaleTool(const Parameters& config):
      UnivariateLookupKalSeedPrescaleTool(config().azimuth_start(),
                                          config().azimuth_step_size(),
                                          config().prescale()){
    for (const auto& name: config().surface_ids()){
      _surface_ids.emplace_back(name, SurfaceId::allIndices_);
    }
  }

  double TrackerExitAzimuthLookupKalSeedPrescaleTool::calculate_observable(const KalSeed& kalseed){
    // search for downward-going KalIntersection with a matching surface
    KalIntersection intersection;
    auto sit = _surface_ids.begin();
    bool adequate = false;
    while ((!adequate) && (sit != _surface_ids.end())){
      const auto& iits = kalseed.intersections(*sit);
      // a surface can be crossed several times going down, for example
      // the foils of the target. select the latest crossing
      for (const auto& iit: iits){
        auto direction = iit->momentum3().Unit().Z();
        if ((0 < direction) && (!adequate || (intersection.time() < iit->time()))){
          intersection = *iit;
          adequate = true;
        }
      }
      sit++;
    }

    // if no intersectiojn found, then force-zero the upstream rv
    // with a value below the lookup table
    auto rv = _xmin - 1.0;
    if (adequate){
      // KinKal and detector coordinates have the same x and y directions
      auto position = intersection.position3().Unit();
      rv = atan2(position.y(), position.x());
    }
    return rv;
  }
} // namespace mu2e

DEFINE_ART_CLASS_TOOL(mu2e::TrackerExitAzimuthLookupKalSeedPrescaleTool)
