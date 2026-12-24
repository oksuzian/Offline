// clang-format off
// C++ includes
#include <iostream>

#include "cetlib_except/exception.h"

// Mu2e includes
#include "Offline/TrackerConditions/inc/TrackerPanelMap.hh"
#include <sstream>

using namespace std;

namespace mu2e {

  TrackerPanelMap::TrackerPanelMap(): ProditionsEntity(cxname) {
    _map.reserve(kMaxPanels);
    for (int i=0; i<kMaxPanels; i++) {
      _tpm_by_mnid[i] = nullptr;
    }
    for (int plane=0; plane<kMaxPlanes; plane++) {
      for (int panel=0; panel<6; panel++) {
        _tpm_by_offline[plane][panel] = nullptr;
      }
    }
//-----------------------------------------------------------------------------
// N(links/DTC) = N(panels/plane) = 6 ... 1 DTC/plane
//-----------------------------------------------------------------------------
    for (int dtc=0; dtc<kMaxPlanes; dtc++) {
      for (int link=0; link<6; link++) {
        _tpm_by_online[dtc][link] = nullptr;
      }
    }
  }

  void TrackerPanelMap::print(ostream& out) const {
  }

//-----------------------------------------------------------------------------
  void TrackerPanelMap::add(const TrkPanelMap::Row& Tpm) {
    if ((Tpm.mnid()        < 0) or (Tpm.mnid()        >= kMaxPanels)         or
        (Tpm.uniquePlane() < 0) or (Tpm.uniquePlane() >= kMaxPlanes)         or
        (Tpm.panel()       < 0) or (Tpm.panel()       >= StrawId::_npanels)  or
        (Tpm.dtc()         < 0) or (Tpm.dtc()         >= kMaxPlanes)         or
        (Tpm.link()        < 0) or (Tpm.link()        >= StrawId::_npanels)) {
      throw cet::exception("TRACKERPANELMAP_BAD_ROW")
        << "TrackerPanelMap: row out of range, mnid:" << Tpm.mnid() << " plane:" << Tpm.uniquePlane()
        << " panel:" << Tpm.panel() << " dtc:" << Tpm.dtc() << " link:" << Tpm.link() << "\n";
    }
    if (_map.size() >= kMaxPanels) { // more rows would move the ones the pointers below refer to
      throw cet::exception("TRACKERPANELMAP_TOO_MANY_ROWS")
        << "TrackerPanelMap: more than " << int(kMaxPanels) << " rows\n";
    }
    _map.push_back(Tpm);
    const TrkPanelMap::Row* r = &_map.back();
    _tpm_by_mnid   [r->mnid()       ]             = r;
    _tpm_by_offline[r->uniquePlane()][r->panel()] = r;
    _tpm_by_online [r->dtc()        ][r->link() ] = r;
  }
} // namespace mu2e
