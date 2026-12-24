#pragma once
#include "chipnomad_lib.h"
#include "edit_history.h"
#include "synth/sample_voice.h"
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <memory>
#include <unistd.h>

namespace touch {
inline bool applyAgeHold(Instrument& inst,int index,bool reset,const SampleAgeFreeze& captured) {
  if (inst.type!=InstrumentType::Sample) return false;
  auto& hold=inst.ageFreeze;
  const bool frozen=hold.active(inst.chip.sample);
  if (!frozen && !captured.active(inst.chip.sample)) return false;
  EditHistoryScope edit(reset ? "Reset Age":"Freeze Age");
  // For a live reset, Undo brings back a held copy of the exact set of
  // attacks, so they cannot change again before the user hears them.
  const auto prior=hold;
  if (reset && !frozen) hold=captured;
  if (!editHistoryCaptureAge(index)) { hold=prior; return false; }
  if (reset || frozen) {
    hold={};
    hold.reset=prior.reset+unsigned(reset);
  } else hold=captured;
  return true;
}

struct AgeTarget {
  int track=-1;
  int chop=0; // 0 is an unsliced sample, otherwise one-based
  float wear=0;
  uint32_t key=0;
  int tenths() const { return int(wear*1000.f+.5f); }
  bool sameDisplay(const AgeTarget& other) const {
    return track==other.track && chop==other.chop && tenths()==other.tenths();
  }
  void format(char* line,size_t size,bool selected) const {
    const char* prefix=selected ? "> ":"";
    const int value=tenths();
    if (chop) snprintf(line,size,"%sT%d Chop %d Wear %3d.%d%%",prefix,track+1,chop,value/10,value%10);
    else snprintf(line,size,"%sT%d Sample Wear %3d.%d%%",prefix,track+1,value/10,value%10);
  }
};

// Always derive the text and Print destination from the same ordering.
// A held sound remains available even when transport status is empty.
inline AgeTarget findAgeTarget(const Instrument& inst,int slot,const PlaybackStatus& status,
                               int preferred,int selectedChop,int rank) {
  if (inst.type!=InstrumentType::Sample) return {};
  const auto& s=inst.chip.sample;
  if (!s.data || !s.age.amount) return {};
  const auto& f=inst.ageFreeze;
  const auto layout=SampleAgeFreeze::identify(s);
  const bool frozen=f.layout==layout;
  const int count=sampleActsAsSliced(&s) ? sampleDecodeSliceCount(s.slice):0;
  for (int i=0;i<PROJECT_MAX_TRACKS;++i) {
    const int t=(std::clamp(preferred,0,PROJECT_MAX_TRACKS-1)+i)%PROJECT_MAX_TRACKS;
    if (frozen) {
      if (!f.last[t]) continue;
      int r=f.last[t]-1;
      if (t==preferred && selectedChop>0 && selectedChop<=count) r=selectedChop-1;
      if (r>=std::max(1,count)) continue;
      if (rank-- > 0) continue;
      const auto hit=f.hit[t][r];
      return {t,count ? r+1:0,SampleAgeFreeze::wear(hit),SampleAgeFreeze::key(hit,t,slot,r)};
    }
    const auto& hit=status.lastAge[t];
    if (!status.transportPlaying || hit.instrumentPlusOne!=slot+1 ||
        hit.pcm!=s.data || hit.layout!=layout || hit.reset!=f.reset ||
        (count ? !hit.chop || hit.chop>count:hit.chop!=0)) continue;
    if (rank-- > 0) continue;
    return {t,hit.chop,hit.wear,hit.phaseKey};
  }
  return {};
}

inline int nextHeldChop(const Instrument& inst,AgeTarget from) {
  const auto& s=inst.chip.sample;
  if (!inst.ageFreeze.active(s) || unsigned(from.track)>=PROJECT_MAX_TRACKS || !from.chop) return 0;
  const int n=sampleDecodeSliceCount(s.slice);
  for (int i=0;i<n;++i) {
    const int r=(from.chop+i)%n;
    if (SampleAgeFreeze::wear(inst.ageFreeze.hit[from.track][r])>0) return r+1;
  }
  return from.chop;
}

// Own a finite one-shot before dispatch. The worker never reads mutable
// project data. The 8 MiB limit also keeps the new slot within Undo's budget.
struct AgePrint {
  InstrumentSample audio{};
  std::unique_ptr<int16_t,decltype(&std::free)> pcm{nullptr,std::free};
  AgeTarget target{};
  char path[PROJECT_SAMPLE_PATH_LENGTH+1]{};
  char relative[PROJECT_SAMPLE_PATH_LENGTH+1]{};
  char error[96]{};
  int source=-1;
  uint64_t session=0;
  const int16_t* identity=nullptr;
  uint32_t layout=0;
  bool written=false;

  const char* prepare(const InstrumentSample& s,AgeTarget selected) {
    if (!s.data || !s.frameCount || !s.sampleRate || (s.channels!=1 && s.channels!=2))
      return "No sample";
    if (s.age.bypass) return "Turn off Bypass";
    if (selected.track<0 || !s.age.amount) return "Play the instrument first";
    if (!(selected.wear>0.f && selected.wear<=1.f)) return "Repeat the sound first";
    bool enabled=false;
    for (auto v:s.ageMix.level) enabled|=v>0;
    if (!enabled) return "Enable an Age type";
    uint32_t first=sampleFirst(s),end=sampleLast(s);
    bool reverse=s.start>s.end;
    if (first>end) std::swap(first,end);
    int count=sampleActsAsSliced(&s) ? sampleDecodeSliceCount(s.slice):0;
    if (count) {
      reverse=false;
      if (selected.chop<1 || selected.chop>count) return "Check chop";
      const auto index=selected.chop-1;
      if (s.sliceBounds[0] || (count>1 && s.sliceBounds[1])) {
        first=s.sliceBounds[index];
        if (index+1<count) end=s.sliceBounds[index+1];
      } else {
        uint32_t a=0,b=0;
        sampleSliceFrames(end-first,count,index,&a,&b);
        end=first+b;
        first+=a;
      }
    } else if (selected.chop) return "Chops changed";
    if (end<=first || end>s.frameCount) return "Check region";
    const size_t frames=end-first;
    if (frames>8u*1024*1024/(s.channels*sizeof(int16_t))) return "Trim to 8 MiB or less";
    const size_t bytes=frames*s.channels*sizeof(int16_t);
    pcm.reset(static_cast<int16_t*>(std::malloc(bytes)));
    if (!pcm) return "Not enough memory";
    std::memcpy(pcm.get(),s.data+size_t(first)*s.channels,bytes);
    if (reverse) for (size_t i=0;i<frames/2;++i) for (int c=0;c<s.channels;++c)
      std::swap(pcm.get()[i*s.channels+c],pcm.get()[(frames-1-i)*s.channels+c]);
    target=selected;
    identity=s.data;
    layout=SampleAgeFreeze::identify(s);
    audio.frameCount=uint32_t(frames);
    audio.sampleRate=s.sampleRate;
    audio.channels=s.channels;
    audio.age=s.age;
    audio.ageMix=s.ageMix;
    audio.data=pcm.get();
    return nullptr;
  }

  bool write(const char* root) {
    if (written || !samplePrintAge(audio,target.wear,target.key)) return false;
    const long long stamp=std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::system_clock::now().time_since_epoch()).count();
    for (int i=0;i<100;i++) {
      snprintf(relative,sizeof(relative),"samples/Recordings/age_%lld.wav",stamp+i);
      if (snprintf(path,sizeof(path),"%s/%s",root,relative)>=int(sizeof(path))) return false;
      // SAF emulates open(), so also check both names before reserving.
      char tmp[sizeof(path)+4];
      snprintf(tmp,sizeof(tmp),"%s.tmp",path);
      if (!::access(path,F_OK) || !::access(tmp,F_OK)) continue;
      int fd=::open(path,O_CREAT|O_EXCL|O_WRONLY,0600);
      if (fd<0) { if (errno==EEXIST) continue; return false; }
      ::close(fd);
      if (!sampleSaveWav16(&audio,path,error,sizeof(error))) { written=true; return true; }
      std::remove(path);
      return false;
    }
    return false;
  }

  bool install(Instrument& dest) {
    if (!written || !pcm || dest.type!=InstrumentType::none) return false;
    if (getInstrumentFunctions(InstrumentType::Sample).init(&dest)) return false;
    auto& s=dest.chip.sample;
    s.data=pcm.release();
    s.frameCount=audio.frameCount;
    s.channels=audio.channels;
    s.sampleRate=audio.sampleRate;
    snprintf(s.path,sizeof(s.path),"%s",relative);
    const unsigned id=uint8_t(source);
    if (target.chop) snprintf(dest.name,sizeof(dest.name),"Age %02u C%u",id,unsigned(uint8_t(target.chop)));
    else snprintf(dest.name,sizeof(dest.name),"Age %02u T%u",id,unsigned(uint8_t(target.track+1)));
    dest.volume=201; // 100 on the touch scale
    return true;
  }
};
}
