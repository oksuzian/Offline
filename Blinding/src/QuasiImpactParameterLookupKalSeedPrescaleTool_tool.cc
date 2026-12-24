// Ed Callaghan
// art tool to prescale KalSeeds via a lookup-table on the ~minimum DS radial coordinate
// September 2024

#include "Offline/Blinding/inc/QuasiImpactParameterLookupKalSeedPrescaleTool.hh"

namespace mu2e{
  QuasiImpactParameterLookupKalSeedPrescaleTool::QuasiImpactParameterLookupKalSeedPrescaleTool(const Parameters& config):
      UnivariateLookupKalSeedPrescaleTool(config().radius_start(),
                                          config().radius_step_size(),
                                          config().prescale()){
    for (const auto& name: config().surface_ids()){
      _surface_ids.emplace_back(name, SurfaceId::allIndices_);
    }
  }

  double QuasiImpactParameterLookupKalSeedPrescaleTool::calculate_observable(const KalSeed& kalseed){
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
      auto helix = intersection.loopHelix();
      rv = hypot(helix.cx(), helix.cy()) - fabs(helix.rad());
    }
    return rv;
  }
} // namespace mu2e

DEFINE_ART_CLASS_TOOL(mu2e::QuasiImpactParameterLookupKalSeedPrescaleTool)
