#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

// The recorder worker owns PCM and counters. The UI only reads phase until join.
class SignalRecorder {
public:
  enum Phase { direct, waiting, running, finished };
  std::atomic<Phase> phase{direct};

  void reset(int rate,int db,bool automatic) {
    quiet=next=stored=0;
    evidence=0;
    required=std::max(2,rate/2000);
    stopFrames=automatic ? rate : 0;
    trigger=int(std::lround(32768*std::pow(10.,db/20.)));
    history.resize(rate>0 ? 2*(rate/10) : 0);
    phase=history.empty() ? direct:waiting;
  }

  template<class Writer>
  void process(Writer& out,int16_t* pcm,int frames) {
    Phase state=phase.load();
    if (state==direct) { out.write(pcm,frames); return; }
    if (state==finished) return;
    int start=0;
    for (int i=0;i<frames;++i) {
      int peak=std::max(std::abs(int(pcm[2*i])),std::abs(int(pcm[2*i+1])));
      if (state==waiting) {
        // Reject isolated spikes without discarding the onset. Evidence decays
        // below the threshold so occasional unrelated peaks cannot accumulate.
        if (peak>=trigger) evidence+=4;
        else evidence=std::max(0,evidence-1);
        if (evidence<required*4) {
          history[next++]=pcm[2*i];
          history[next++]=pcm[2*i+1];
          if (next==history.size()) next=0;
          stored=std::min(history.size(),stored+2);
          continue;
        }
        if (stored>next) out.write(history.data()+next,(stored-next)/2);
        if (next) out.write(history.data(),next/2);
        start=i;
        phase=state=running;
      }
      if (stopFrames) {
        // Release 6 dB below the trigger to retain quiet decays.
        quiet=peak<trigger/2 ? quiet+1:0;
        if (quiet>=stopFrames) {
          out.write(pcm+2*start,i-start+1);
          phase=finished;
          return;
        }
      }
    }
    if (state==running) out.write(pcm+2*start,frames-start);
  }
private:
  std::vector<int16_t> history;
  size_t next=0,stored=0;
  int quiet=0,stopFrames=0,trigger=0,evidence=0,required=0;
};
