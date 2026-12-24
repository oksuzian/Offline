
//
//  Utility class to print PrimaryParticle
//
#ifndef Print_inc_PrimaryParticlePrinter_hh
#define Print_inc_PrimaryParticlePrinter_hh

#include <cstring>
#include <iostream>
#include <set>
#include <string>

#include "Offline/MCDataProducts/inc/PrimaryParticle.hh"
#include "Offline/Print/inc/GenParticlePrinter.hh"
#include "Offline/Print/inc/ProductPrinter.hh"
#include "Offline/Print/inc/SimParticlePrinter.hh"
#include "art/Framework/Principal/Handle.h"

namespace mu2e {

class PrimaryParticlePrinter : public ProductPrinter {
 public:
  PrimaryParticlePrinter() {}
  PrimaryParticlePrinter(const Config& conf) : ProductPrinter(conf) {
    gprint_.setVerbose(verbose());
    sprint_.setVerbose(verbose());
  }

  // all the ways to request a printout
  void Print(art::Event const& event, std::ostream& os = std::cout) override;
  void Print(const art::Handle<PrimaryParticle>& handle,
             std::ostream& os = std::cout);
  void Print(const art::ValidHandle<PrimaryParticle>& handle,
             std::ostream& os = std::cout);
  void Print(const mu2e::PrimaryParticle& obj, int ind = -1,
             std::ostream& os = std::cout);
  void PrintHeader(const std::string& tag, std::ostream& os = std::cout);

 private:
  // true if the SimParticles were dropped from the file; says so once per tag
  bool particlesDropped(const mu2e::PrimaryParticle& obj,
                        const std::string& tag, std::ostream& os);

  GenParticlePrinter gprint_;
  SimParticlePrinter sprint_;
  std::set<std::string> dropped_;  // tags already reported as dropped
};

}  // namespace mu2e
#endif
