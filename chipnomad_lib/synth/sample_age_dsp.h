#pragma once

#include "../project_instruments.h"
#include <cstdint>

// Per-voice DSP only. A single wear value is supplied by the sequencer at
// each attack. No processing state is shared between tracks or stereo pairs.
class SampleAgeDSP {
  using Mix=SampleAgeMix;
  struct Level {
    float value=0, target=0, step=0;
    unsigned remaining=0;
    void set(float next,unsigned frames) {
      if (!frames) {
        value=target=next;
        remaining=0;
      } else if (target!=next) {
        target=next;
        step=(target-value)/frames;
        remaining=frames;
      }
    }
    float advance() {
      if (remaining) {
        value+=step;
        if (!--remaining) value=target;
      }
      return value;
    }
  } levels_[Mix::Count];

  float wear_=0, rate_=0;
  float low_[2]{},high_[2]{},pole_=0,attack_=0,decay_=0;
  float peak_=0,release_=0;
  float held_[2]{},quantizer_=0;
  unsigned period_=1,hold_=0;
  static constexpr unsigned size=256;
  float line_[size][2]{};
  unsigned index_=0,valid_=0;
  float wobble_=0,flutter_=0,dip_=0,delay_=0;
  float slowStep_=0,fastStep_=0,dipStep_=0;

  void targets(const InstrumentSample& sample,unsigned ramp);
  void unstable(float* stereo,float wet);
  void warm(float* stereo,float wet);
  void digital(float* stereo,float wet);
 public:
  void start(const InstrumentSample& sample,float wear,float rate,uint32_t key);
  void update(const InstrumentSample& sample);
  void process(float* stereo);
};
