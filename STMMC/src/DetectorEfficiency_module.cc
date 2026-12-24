// Sums the energy that each event deposits in one of the STM crystals. Events with no deposit are stored with zero energy, so that the efficiency can be normalized
// Original author: Pawel Plesniak

// stdlib includes
#include <cmath>
#include <iostream>
#include <stdio.h>
#include <string>

// art includes
#include "art/Framework/Core/EDAnalyzer.h"
#include "art/Framework/Principal/Event.h"
#include "art/Framework/Principal/Handle.h"

// exception handling
#include "cetlib_except/exception.h"

// fhicl includes
#include "canvas/Utilities/InputTag.h"
#include "fhiclcpp/types/Atom.h"

// message handling
#include "messagefacility/MessageLogger/MessageLogger.h"

// Offline includes
#include "Offline/MCDataProducts/inc/StepPointMC.hh"

// ROOT includes
#include "art_root_io/TFileService.h"
#include "TNtuple.h"


namespace mu2e {
    class DetectorEfficiency : public art::EDAnalyzer {
      public:
            using Name=fhicl::Name;
            using Comment=fhicl::Comment;
            struct Config {
                fhicl::Atom<std::string> detector{Name("Detector"), Comment("Crystal to use, \"HPGe\" or \"LaBr\"")};
            };
            using Parameters=art::EDAnalyzer::Table<Config>;
            explicit DetectorEfficiency(const Parameters& pset);
            void analyze(art::Event const& event);
            void endJob();
      private:
            bool verbose = false;
            TNtuple* _nt = nullptr;
            std::string detector = "";
            const double xBeamCentre = -3904.0; // The HPGe is at smaller x, the LaBr at larger x
            double E = 0.0;
            unsigned long acceptedSteps = 0, rejectedSteps = 0, countedEvents = 0;
    };

    DetectorEfficiency::DetectorEfficiency(const Parameters& config):
        art::EDAnalyzer{config},
        detector(config().detector()) {
            if (detector != "HPGe" && detector != "LaBr")
                throw cet::exception("Configuration") << "Detector must be \"HPGe\" or \"LaBr\", not \"" << detector << "\"\n";
            art::ServiceHandle<art::TFileService> tfs;
            _nt = tfs->make<TNtuple>("nt", "Energy Deposit", "E");
        };

    void DetectorEfficiency::analyze(art::Event const& event) {
        countedEvents++;
        auto const& StepPointMCs = *event.getValidHandle<StepPointMCCollection>("g4run:STMDet");

        // Collect the associated StepPointMC energy
        E = 0.0;
        for (const StepPointMC &step : StepPointMCs) {
            if ((step.position().x() < xBeamCentre) == (detector == "HPGe")) {
                E += step.ionizingEdep();
                acceptedSteps++;
            }
            else
                rejectedSteps++;
        };
        _nt->Fill(E);
        return;
    };

    void DetectorEfficiency::endJob() {
        mf::LogInfo log("DetectorEfficiency");
        log << "========= Data summary =========\n";
        log << "Accepted steps: " << acceptedSteps << "\n";
        log << "Rejected steps: " << rejectedSteps << "\n";
        log << "Counted events: " << countedEvents << "\n";
        log << "================================\n";
    };
};

DEFINE_ART_MODULE(mu2e::DetectorEfficiency)
