#pragma once
#include "project.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace touch::music {

// The analysis worker never borrows a sample from the editor. The offsets are
// absolute frame numbers so a later copy can be checked against in-place edits.
struct Input {
  static constexpr int limit=40;
  int rate=0,channels=0,frames=0,count=0;
  uint32_t first=0,last=0;
  std::array<uint32_t,limit> start{};
  std::vector<int16_t> pcm;
  size_t stride() const { return size_t(frames)*channels; }
  static Input copy(const InstrumentSample& s) {
    Input in;
    if (!s.data || !s.frameCount || (s.channels!=1 && s.channels!=2) ||
        s.sampleRate<8000 || s.sampleRate>192000 || s.start>=s.end) return in;
    in.first=sampleFirst(s); in.last=sampleLast(s);
    if (in.last<=in.first || in.last>s.frameCount) return {};
    in.rate=int(s.sampleRate); in.channels=s.channels;
    in.frames=(in.rate+2)/5;
    const auto length=in.last-in.first;
    in.count=int(std::min<unsigned>(limit,length/in.frames));
    if (in.count<8) return {};
    const double interval=double(length)/in.count;
    const auto n=in.stride();
    in.pcm.reserve(n*in.count);
    for (int i=0;i<in.count;++i) {
      // Avoid repeatedly sampling the same beat in long even loops.
      const double phase=.15+.7*std::fmod(i*.618033989+.5,1.);
      in.start[i]=in.first+uint32_t(i*interval+(interval-in.frames)*phase);
      const auto* src=s.data+size_t(in.start[i])*in.channels;
      in.pcm.insert(in.pcm.end(),src,src+n);
    }
    return in;
  }
  bool matches(const InstrumentSample& s) const {
    if (!count || !s.data || rate!=int(s.sampleRate) || channels!=s.channels ||
        first!=sampleFirst(s) || last!=sampleLast(s) || last>s.frameCount || s.start>=s.end)
      return false;
    const size_t n=stride();
    for (int i=0;i<count;++i)
      if (std::memcmp(pcm.data()+i*n,s.data+size_t(start[i])*channels,n*sizeof(int16_t))) return false;
    return true;
  }
};

// Explicit copy only. No project data, undo or file format change until the
// user applies the suggestion in Evolve. Validate on opening and on use.
struct Clipboard {
  int slot=-1;
  EvolveKey key{};
  std::string file;
  std::shared_ptr<const Input> input;
  void clear() { *this={}; }
  bool available(const Project& project) {
    if (slot<0 || slot>=PROJECT_MAX_INSTRUMENTS || !input) return false;
    const auto& inst=project.instruments[slot];
    if (inst.type==InstrumentType::Sample && file==inst.chip.sample.path &&
        input->matches(inst.chip.sample)) return true;
    clear();
    return false;
  }
};
inline Clipboard copiedKey;

inline int followers(const Project& p) {
  int count=0;
  for (const auto& ph:p.phrases) {
    const auto& e=ph.evolve;
    if (((e.pitchCents && e.pitchMode) || (e.filling() && e.fill.scaleRange)) && !e.ownKey && e.any()) ++count;
  }
  return count;
}
} // namespace touch::music
