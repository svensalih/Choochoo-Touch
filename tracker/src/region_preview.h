#pragma once
#include "project_instruments.h"
#include "synth/sample_voice.h"
#include <algorithm>
#include <atomic>

// A raw, native-speed audition using the existing preview voice. Only the
// PCM is borrowed. Bind/unbind with the audio device locked.
// While running, the UI only publishes one complete pair of markers + Loop.
class RegionPreview {
  InstrumentSample source{};
  std::atomic<uint64_t> request{0};
  uint64_t applied=0;
  uint32_t first=0,last=0;
  double step=1;
  bool running=false;
  static constexpr uint64_t repeat=uint64_t(1)<<63;
public:
  bool matches(const void* data) const { return data && data==source.data; }
  void clear() { source.data=nullptr; running=false; }
  bool update(const InstrumentSample& s,bool loop) {
    if (!matches(s.data) || s.frameCount!=source.frameCount || s.start>=s.end) return false;
    uint64_t a=sampleFirst(s),b=sampleLast(s);
    if (b>=0x80000000ULL) return false;
    request.store(a|(b<<32)|(loop?repeat:0),std::memory_order_release);
    return true;
  }
  bool begin(const InstrumentSample& s,int outputRate,bool loop) {
    if (!s.data || !s.frameCount || !s.sampleRate || outputRate<=0 ||
        (s.channels!=1 && s.channels!=2) || s.start>=s.end) return false;
    source.data=s.data;
    source.frameCount=s.frameCount;
    source.sampleRate=s.sampleRate;
    source.channels=s.channels;
    source.sustain=255;
    step=double(s.sampleRate)/outputRate;
    applied=0;
    running=true;
    return update(s,loop);
  }
  // Returns the next source frame, or -1 once a one-shot has finished.
  int render(SampleVoice& voice,float* out,int frames) {
    const auto next=request.load(std::memory_order_acquire);
    if (running && next!=applied) {
      first=uint32_t(next);
      last=std::max(first+1,uint32_t((next&~repeat)>>32));
      source.trimFirst=first; source.trimLast=last;
      source.start=0; source.end=255;
      const auto pos=voice.playbackFrame();
      voice.configure(&source,0,1,100,0,255,(next&repeat)?1:0,20000,0);
      if (!applied || pos<first || (pos>=last && (next&repeat))) voice.noteOn();
      else if (pos>=last) { voice.kill(); running=false; }
      applied=next;
    }
    const double from=voice.playbackFrame();
    voice.render(out,frames);
    if (!running) return -1;
    if (applied&repeat) {
      // Smooth a discontinuous splice without shortening the loop. The
      // instrument's separate loop-start marker never moves the audition.
      const double fade=std::min(source.sampleRate*.0007,(last-first)/16.);
      if (fade>step) {
        double pos=from;
        for (int i=0;i<frames;++i,pos+=step) {
          if (pos>=last) pos-=last-first;
          if (last-pos>=fade) continue;
          float mix=float(1-(last-pos)/fade);
          for (int c=0;c<2;++c) {
            float head=source.data[size_t(first)*source.channels+(source.channels==2?c:0)]/32768.f;
            out[2*i+c]+=mix*(head-out[2*i+c]);
          }
        }
      }
    }
    if (!voice.active() || voice.playbackFrame()>=last) running=false;
    return running ? int(voice.playbackFrame()):-1;
  }
};
