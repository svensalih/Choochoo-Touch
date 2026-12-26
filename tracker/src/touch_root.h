#pragma once
#include "touch_root_detect.h"
#include <chrono>
#include <cstdio>
#include <future>
#include <memory>
#include <string>

namespace touch::root {

inline const char* name(int key) {
  static constexpr const char* labels[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
  return labels[key%12];
}

struct Editor {
  enum Status { manual, working, found, unclear, tooShort, unavailable } status=manual;
  int slot=-1, saved=0, draft=0, octave=4;
  Estimate suggestion{};
  void open(int index,const InstrumentSample& s) {
    close();
    slot=index;
    pcm=s.data;
    file=s.path;
    frames=s.frameCount;
    first=sampleFirst(s);
    last=sampleLast(s);
    channels=s.channels;
    rate=s.sampleRate;
    saved=draft=s.rootMidi;
    octave=draft ? draft/12-1:4;
    status=manual;
    suggestion={};
  }
  void close() {
    cancel();
    slot=-1;
    pcm=nullptr;
  }
  bool matches(int index,const InstrumentSample& s) const {
    return slot>=0 && slot==index && pcm==s.data && rate==s.sampleRate &&
      frames==s.frameCount && channels==s.channels && first==sampleFirst(s) &&
      last==sampleLast(s) && saved==s.rootMidi && file==s.path;
  }
  bool apply(int index,InstrumentSample& s) {
    if (!matches(index,s) || status==working || draft==saved) return false;
    s.rootMidi=uint8_t(draft);
    return true;
  }
  void choose(int row,int column) {
    cancel();
    status=manual;
    if (row==7 || row==8) draft=12*(octave+1)+6*(row-7)+column;
    else if (row==10 || row==11) {
      octave=5*(row-10)+column;
      draft=12*(octave+1)+draft%12;
    } else if (row==12 && column==1) draft=0;
  }
  bool selected(int row,int column) const {
    if (row==7 || row==8) return draft && draft%12==6*(row-7)+column;
    return (row==10 || row==11) && octave==5*(row-10)+column;
  }
  void start(int index,const InstrumentSample& s) {
    if (!matches(index,s) || job.valid()) return;
    try {
      auto input=Input::copy(s);
      if (input.pcm.empty()) { status=s.data ? tooShort:unavailable; return; }
      stop=std::make_shared<std::atomic<bool>>(false);
      job=std::async(std::launch::async,[input=std::move(input),flag=stop] {
        return detect(input,*flag);
      });
      status=working;
    } catch (...) { status=unavailable; }
  }
  // Also drain cancelled work. Never destroy a running future on a tap.
  bool poll() {
    if (!job.valid() || job.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return false;
    Estimate result;
    try { result=job.get(); }
    catch (...) {
      if (stop->load()) return false;
      status=unavailable;
      return true;
    }
    if (stop->load() || slot<0 || status!=working) return false;
    if (!result.midi) { status=unclear; return true; }
    status=found;
    suggestion=result;
    draft=result.midi;
    octave=draft/12-1;
    return true;
  }
private:
  const int16_t* pcm=nullptr;
  uint32_t first=0,last=0,frames=0,rate=0;
  int channels=0;
  std::string file;
  std::shared_ptr<std::atomic<bool>> stop;
  std::future<Estimate> job;
  void cancel() { if (stop) stop->store(true); }
};
} // namespace touch::root
