////////////////////////////////////////////////////////////////////////
/// \file  CosmicCORSIKA_module.cc
/// \brief Generator for cosmic-ray secondaries based on pre-generated CORSIKA binary outputs.
///
/// \author Stefano Roberto Soleti roberto@lbl.gov
////////////////////////////////////////////////////////////////////////

#include "Offline/Sources/inc/CosmicCORSIKA.hh"

using CLHEP::Hep3Vector;
using CLHEP::HepLorentzVector;

namespace mu2e {

  CosmicCORSIKA::CosmicCORSIKA(const Config &conf, SeedService::seed_t seed)
      : _fluxConstant(conf.fluxConstant()),
        _tOffset(conf.tOffset()),
        _projectToTargetBox(conf.projectToTargetBox()),
        _showerAreaExtension(conf.showerAreaExtension()), // mm
        _targetBoxXmin(conf.targetBoxXmin()), // mm
        _targetBoxXmax(conf.targetBoxXmax()),  // mm
        _targetBoxYmin(conf.targetBoxYmin()), // mm
        _targetBoxYmax(conf.targetBoxYmax()),  // mm
        _targetBoxZmin(conf.targetBoxZmin()), // mm
        _targetBoxZmax(conf.targetBoxZmax()),  // mm
        _cosZAxis(cos(conf.zAxisAngle() * CLHEP::degree)),
        _sinZAxis(sin(conf.zAxisAngle() * CLHEP::degree)),
        _engine(seed),
        // The shower core has to be spread over the full area that the particles are wrapped into
        _randFlatX(_engine, -(_targetBoxXmax-_targetBoxXmin+2*_showerAreaExtension)/2, +(_targetBoxXmax-_targetBoxXmin+2*_showerAreaExtension)/2),
        _randFlatZ(_engine, -(_targetBoxZmax-_targetBoxZmin+2*_showerAreaExtension)/2, +(_targetBoxZmax-_targetBoxZmin+2*_showerAreaExtension)/2)
  {
  }

  void CosmicCORSIKA::openFile(ifstream *f, unsigned &runNumber, float &lowE, float &highE)
  {
    input = f;
    _current_event_number = -1;
    _event_count = 0;
    _run_number = -1;
    _infmt = Format::UNDEFINED;

    while( input->read(_buf.ch, 4)) {
      unsigned reclen = _buf.in[0];
      // CORSIKA records are in units of 4 bytes
      if(reclen % 4) {
        throw std::runtime_error("Error: record size not a multiple of 4");
      }

      // We will be looking at at least 8 bytes to determine the
      // input file format, and all real CORSIKA records are longer
      // than that.
      if(reclen < 2*4) {
        throw std::runtime_error("Error: reclen too small");
      }

      if(reclen > 4*_fbsize_words) {
        throw std::runtime_error("Error: reclen too big");
      }

      // Read the full record
      if(!input->read(_buf.ch, reclen)) {
        break;
      }

      // Determine the format and and store the decision for future blocks.
      // We are starting file read, so should see the RUNH marker
      // In COMPACT format each block is preceded by 4 bytes
      // giving the size of the block in words.

      if(!strncmp(_buf.ch+0, "RUNH", 4)) {
        std::cout<<"Reading NORMAL format"<<std::endl;
        _infmt = Format::NORMAL;
      }
      else if(!strncmp(_buf.ch+4, "RUNH", 4)) {
        std::cout<<"Reading COMPACT format"<<std::endl;
        _infmt = Format::COMPACT;
      }
      else {
        throw std::runtime_error("Error: did not find the RUNH record to determine COMPACT flag");
      }

      unsigned iword = 0;
      if(_infmt == Format::COMPACT) {
        // Move to the beginning of the actual block
        ++iword;
      }

      if(!strncmp(_buf.ch+4*iword, "RUNH", 4)) {
        runNumber = lrint(_buf.fl[1+iword]);
        lowE = float(_buf.fl[16+iword]);
        highE = float(_buf.fl[17+iword]);
      }

      break;

    }
    if(_infmt == Format::UNDEFINED) {
      throw std::runtime_error("Error: could not read the RUNH record at the start of the file");
    }
    input->clear();
    input->seekg(0, ios::beg);
    _record_words = 0;
    _iword = 0;
  }

  CosmicCORSIKA::~CosmicCORSIKA(){
  }


  float CosmicCORSIKA::wrapvarBoxNo(const float var, const float low, const float high, int &boxno)
  {
    //wrap variable so that it's always between low and high
    boxno = int(floor(var / (high - low)));
    return (var - (high - low) * floor(var / (high - low))) + low;
  }

  bool CosmicCORSIKA::readRecord() {
      // FORTRAN sequential records are prefixed with their length
      // in a 4-byte word
      unsigned reclen = 0;
      if(!input->read(reinterpret_cast<char*>(&reclen), 4)) {
        return false;
      }

      // CORSIKA records are in units of 4 bytes
      if(reclen % 4) {
        throw std::runtime_error("Error: record size not a multiple of 4");
      }

      // We will be looking at at least 8 bytes to determine the
      // input file format, and all real CORSIKA records are longer
      // than that.
      if(reclen < 2*4) {
        throw std::runtime_error("Error: reclen too small");
      }

      if(reclen > 4*_fbsize_words) {
        throw std::runtime_error("Error: reclen too big");
      }

      // Read the full record
      if(!input->read(_buf.ch, reclen)) {
        return false;
      }

      // Here we expect the FORTRAN end of record padding,
      // read and verify its value.
      unsigned padding = 0;
      if(!input->read(reinterpret_cast<char*>(&padding), 4)) {
        return false;
      }
      if(padding != reclen) {
        throw std::runtime_error("Error: unexpected FORTRAN record end padding");
      }

      _record_words = reclen/4;
      _iword = 0;
      return true;
  }

  // Reads the particles of one shower. A shower can span several records, and
  // a record can hold several showers, so the position in the record is kept
  // between the calls.
  bool CosmicCORSIKA::genEvent(std::map<std::pair<int,int>, GenParticleCollection> &particles_map) {

      const float xOffset = _randFlatX.fire();
      const float zOffset = _randFlatZ.fire();

      unsigned n_part = 0;
      while( _iword < _record_words || readRecord() ) {

          unsigned iword = _iword;
          unsigned block_words = (_infmt == Format::COMPACT) ?
            _buf.in[iword] : 273;

          if(!block_words) {
            throw std::runtime_error("Got block_words = 0\n");
          }

          if(_infmt == Format::COMPACT) {
            // Move to the beginning of the actual block
            ++iword;
          }

          if(block_words > _record_words - iword) {
            throw std::runtime_error("Error: block runs past the end of its record");
          }

          std::string event_marker =
            (_infmt == Format::NORMAL || !_event_count) ? "EVTH" : "EVHW";

          // A shower ends where the next one or the end of run record starts.
          // That block is left for the next call.
          if(n_part > 0 && (!strncmp(_buf.ch+4*iword, event_marker.data(), 4) ||
                            !strncmp(_buf.ch+4*iword, "RUNE", 4))) {
            return true;
          }

          // Determine the type of the data block
          if(!strncmp(_buf.ch+4*iword, "RUNH", 4)) {
            _run_number = lrint(_buf.fl[1+iword]);
          }
          else if(!strncmp(_buf.ch+4*iword, "RUNE", 4)) {
            unsigned end_run_number = lrint(_buf.fl[1+iword]);
            unsigned end_event_count = lrint(_buf.fl[2+iword]);
            if(end_run_number != _run_number) {
              throw std::runtime_error("Error: run number mismatch in end of run record\n");
            }
            if(_event_count != end_event_count) {
              std::cerr<<"RUNE: _event_count = "<<_event_count<<" end record = "<<end_event_count<<std::endl;
              throw std::runtime_error("Error: event count mismatch in end of run record\n");
            }
            // Exit the read loop at the end of run
            _primaries = 0;
            return false;
          }
          else if(!strncmp(_buf.ch+4*iword, event_marker.data(), 4)) {
            ++_event_count;
            _current_event_number = lrint(_buf.fl[1+iword]);
            ++_primaries;
          }
          else if(!strncmp(_buf.ch+4*iword, "EVTE", 4)) {
            unsigned end_event_number = lrint(_buf.fl[1+iword]);
            if(end_event_number != _current_event_number) {
              throw std::runtime_error("Error: event number mismatch in end of event record\n");
            }
          }
          else if(!strncmp(_buf.ch+4*iword, "LONG", 4)) {
            // Longitudinal shower profile, no particles
          }
          else {
            for (unsigned i_part = 0; i_part < block_words; i_part+=7) {
              unsigned id = _buf.fl[iword + i_part] / 1000;
              if (id == 0 || extraInfoIds.count(id))
                continue;
              if (i_part + 7 > block_words) {
                throw std::runtime_error("Error: particle data run past the end of the block");
              }
              n_part++;
              const int pdgId = corsikaToPdgId.at(id);
              // CORSIKA (x,y,up) -> Mu2e (z,x,y), for the momentum and for the position,
              // after a rotation about the vertical axis by zAxisAngle
              const float P_north = _buf.fl[iword + i_part + 1] * _GeV2MeV;
              const float P_west = _buf.fl[iword + i_part + 2] * _GeV2MeV;
              const float P_x = _cosZAxis * P_west - _sinZAxis * P_north;
              const float P_y = -_buf.fl[iword + i_part + 3] * _GeV2MeV;
              const float P_z = _cosZAxis * P_north + _sinZAxis * P_west;

              const float north = _buf.fl[iword + i_part + 4] * _cm2mm;
              const float west = _buf.fl[iword + i_part + 5] * _cm2mm;

              int boxnox = 0, boxnoz = 0;

              const float x = wrapvarBoxNo(_cosZAxis * west - _sinZAxis * north + xOffset, _targetBoxXmin - _showerAreaExtension, _targetBoxXmax + _showerAreaExtension, boxnox);
              const float z = wrapvarBoxNo(_cosZAxis * north + _sinZAxis * west + zOffset, _targetBoxZmin - _showerAreaExtension, _targetBoxZmax + _showerAreaExtension, boxnoz);
              std::pair xz(boxnox, boxnoz);
              const float m = pdt->particle(pdgId).mass(); // to MeV

              const float energy = safeSqrt(P_x * P_x + P_y * P_y + P_z * P_z + m * m);

              const Hep3Vector position(x, _targetBoxYmax, z);
              const HepLorentzVector mom4(P_x, P_y, P_z, energy);

              const float particleTime = _buf.fl[iword + i_part + 6]; // ns
              GenParticle part(static_cast<PDGCode::type>(pdgId),
                    GenId::cosmicCORSIKA, position, mom4,
                    particleTime);

              if (particles_map.count(xz) == 0) {
                GenParticleCollection parts;
                parts.push_back(part);
                particles_map.insert({xz, parts});
              } else {
                particles_map[xz].push_back(part);
              }
            }

          }

          // Move to the next block
          _iword = iword + block_words;

      } // loop over blocks
      throw std::runtime_error("Error: file ended before the RUNE record");
  }

  bool CosmicCORSIKA::generate( GenParticleCollection& genParts, unsigned long long &primaries)
  {
    // loop over particles in the truth object
    bool passed = false;
    while (!passed) {
      if (_particles_map.size() == 0)
      {
        if (!genEvent(_particles_map)) {
          return false;
        }
      }

      GenParticleCollection particles = _particles_map.begin()->second;
      GenParticleCollection crossingParticles;

      float timeOffset = std::numeric_limits<float>::max();
      primaries = _primaries;

      for (unsigned int i = 0; i < particles.size(); i++) {
        GenParticle particle = particles[i];

        _targetBoxIntersections.clear();
        VectorVolume particleTarget(particle.position(), particle.momentum().vect(),
                                    _targetBoxXmin, _targetBoxXmax,
                                    _targetBoxYmin, _targetBoxYmax,
                                    _targetBoxZmin, _targetBoxZmax);

        particleTarget.calIntersections(_targetBoxIntersections);

        if (_targetBoxIntersections.size() > 0 || !_projectToTargetBox)
          crossingParticles.push_back(particle);

        if (particle.time() < timeOffset)
          timeOffset = particle.time();
      }

      for (unsigned int i = 0; i < crossingParticles.size(); i++) {
          GenParticle part = crossingParticles[i];
          genParts.push_back(GenParticle(part.pdgId(), part.generatorId(), part.position(), part.momentum(), part.time()+_tOffset-timeOffset));
      }
      _particles_map.erase(_particles_map.begin()->first);

      if (genParts.size() != 0) {
        passed = true;
        _primaries = 0;
      }

    }

    return true;

  }

}// end namespace
