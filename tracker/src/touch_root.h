#pragma once
#include "touch_root_detect.h"
#include "touch_key_detect.h"
#include "touch_tempo_detect.h"
#include "touch_tempo.h"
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
  music::Result keys{};
  bool keyView=false,projectTarget=false,tempoView=false;
  tempo::Draft tempoDraft{};
  tempo::State pulse=tempo::State::shortClip;
  bool hasTempoPage() const { return tempoDraft.seconds>0; }
  int pick=-1;
  EvolveKey picked() const {
    return pick>=0 && pick<keys.count ? keys.choices[pick]:EvolveKey{};
  }
  bool currentAudio(const InstrumentSample& s) const {
    if (!matches(slot,s)) return false;
    if (musicInput && musicInput->count && !musicInput->matches(s)) return false;
    if (beatInput && beatInput->rate && !beatInput->matches(s)) return false;
    return !noteInput || noteInput->matches(s);
  }
  void copyForPitch() const {
    if (pick>=0 && keyView) music::copiedKey={slot,picked(),file,musicInput};
  }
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
    clearResult();
    slot=-1;
    pcm=nullptr;
  }
  bool matches(int index,const InstrumentSample& s) const {
    return slot>=0 && slot==index && pcm==s.data && rate==s.sampleRate &&
      frames==s.frameCount && channels==s.channels && first==sampleFirst(s) &&
      last==sampleLast(s) && saved==s.rootMidi && file==s.path;
  }
  bool apply(int index,InstrumentSample& s) {
    if (tempoView || keyView || !matches(index,s) || status==working || draft==saved || !currentAudio(s)) return false;
    s.rootMidi=uint8_t(draft);
    return true;
  }
  void choose(int row,int column) {
    cancel();
    noteInput.reset();
    status=manual;
    if (row==7 || row==8) draft=12*(octave+1)+6*(row-7)+column;
    else if (row==10 || row==11) {
      octave=5*(row-10)+column;
      draft=12*(octave+1)+draft%12;
    } else if (row==12 && column==1) draft=0;
  }
  bool selected(int row,int column) const {
    if (tempoView) {
      if (row==6) return !tempoDraft.bars && tempoDraft.detected && column==tempoDraft.ratio;
      if (row==8) return column>=0 && column<5 && tempoDraft.bars==(1<<column);
      return row==10 && tempoDraft.confirm;
    }
    if (keyView) return pick>=0 && (row==5+pick || row==(projectTarget ? 11:10));
    if (row==7 || row==8) return draft && draft%12==6*(row-7)+column;
    return (row==10 || row==11) && octave==5*(row-10)+column;
  }
  void start(int index,const InstrumentSample& s) {
    if (!matches(index,s) || status==working) return;
    clearResult();
    try {
      noteInput=std::make_shared<Input>(Input::copy(s));
      if (noteInput->pcm.empty()) {
        noteInput.reset();
        status=s.data ? tooShort:unavailable;
        return;
      }
      musicInput=std::make_shared<music::Input>(music::Input::copy(s));
      beatInput=std::make_shared<tempo::Input>(tempo::Input::copy(s));
      status=working;
      // A quick reopen may race a cancelled worker. Queue just the newest
      // request, then launch it after poll drains the previous future.
      if (job.valid()) queued=true;
      else launch();
    } catch (...) { status=unavailable; }
  }
  bool poll() {
    if (!job.valid() || job.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return false;
    Analysis result;
    bool failed=false;
    try { result=job.get(); }
    catch (...) { failed=true; }
    if (queued) {
      queued=false;
      try { launch(); }
      catch (...) { status=unavailable; }
      return true;
    }
    if (stop->load() || slot<0 || status!=working) return false;
    if (failed) { status=unavailable; return true; }
    keys=result.keys;
    suggestion=result.note;
    keyView=keys.count>0;
    status=suggestion.midi ? found:unclear;
    pulse=result.beat.state;
    if (beatInput->rate) tempoDraft={result.beat.bpm,double(last-first)/rate};
    tempoView=!keyView && result.beat.bpm>0;
    if (suggestion.midi && !keyView && !tempoView) useNote();
    return true;
  }
  void useNote() {
    tempoView=keyView=projectTarget=tempoDraft.confirm=false;
    if (status==found) {
      draft=suggestion.midi;
      octave=draft/12-1;
    }
  }
private:
  struct Analysis { Estimate note; music::Result keys; tempo::Result beat; };
  const int16_t* pcm=nullptr;
  uint32_t first=0,last=0,frames=0,rate=0;
  int channels=0;
  std::string file;
  std::shared_ptr<const Input> noteInput;
  std::shared_ptr<const music::Input> musicInput;
  std::shared_ptr<const tempo::Input> beatInput;
  std::shared_ptr<std::atomic<bool>> stop;
  std::future<Analysis> job;
  bool queued=false;
  void launch() {
    stop=std::make_shared<std::atomic<bool>>(false);
    job=std::async(std::launch::async,[notes=noteInput,part=musicInput,beats=beatInput,flag=stop] {
      const auto note=detect(*notes,*flag);
      // A stable bass note does not rule out a polyphonic backing.
      return Analysis{note,music::detect(*part,*flag),tempo::detect(*beats,*flag)};
    });
  }
  void clearResult() {
    keys={}; suggestion={};
    tempoView=keyView=projectTarget=false;
    tempoDraft={}; pulse=tempo::State::shortClip;
    beatInput.reset();
    pick=-1;
    noteInput.reset(); musicInput.reset();
  }
  void cancel() { queued=false; if (stop) stop->store(true); }
};
} // namespace touch::root
