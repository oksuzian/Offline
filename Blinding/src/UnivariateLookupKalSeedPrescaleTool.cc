// Ed Callaghan
// Interface for art tool to calculate a single-variable functional prescale
// September 2024

// stl
#include <string>

// cetlib_except
#include "cetlib_except/exception.h"

// mu2e
#include "Offline/Blinding/inc/UnivariateLookupKalSeedPrescaleTool.hh"

namespace mu2e{
  // TODO
  // read in from GlobalConstantsService, or third-party
  // propagating from config is just ridiculous
  UnivariateLookupKalSeedPrescaleTool::UnivariateLookupKalSeedPrescaleTool(double xmin, double step_size, std::vector<double> coordinates){
    // these are probabilities to keep a track
    for (const auto& coordinate: coordinates){
      if (!((0.0 <= coordinate) && (coordinate <= 1.0))){
        std::string msg = "prescale table entry outside of [0, 1]: "
                        + std::to_string(coordinate);
        throw cet::exception("UnivariateLookupKalSeedPrescaleTool") << msg << std::endl;
      }
    }

    _xmin = xmin;
    _xmax = _xmin + step_size * coordinates.size();
    // can throw
    _spline = cardinal_cubic_b_spline(coordinates.begin(), coordinates.end(),
                                      xmin, step_size);
  }

  double UnivariateLookupKalSeedPrescaleTool::calculate_acceptance_rate(const KalSeed& kalseed){
    double x = this->calculate_observable(kalseed);
    double rv = 0.0;
    if ((_xmin <= x) && (x < _xmax)){
      rv = _spline(x);
    }
    return rv;
  }
} // namespace mu2e
