#include "touch_batch.h"
#include <cstdio>
#include "live_preview.h"
// Phase 3 (LAZY slice mode) engine-level tests. The UI layer
// (screen_sample_settings.cpp) is not part of the test build; what cannot be
// automated here (marker rendering, key handling, the tap-PLAY/EDIT-drop
// interaction) stays on the manual checklist at the bottom of this file.
//
// The user-facing interaction model (user directive, supersedes plan §6):
//   tap PLAY  -> toggles a full-sample playback that keeps running after the
//                key is released (guarded in app.cpp via
//                sampleLazyPlaybackActive)
//   EDIT click -> drops a slice at the playback marker's position
#include "doctest.h"
#include "../../chipnomad_lib/project_instruments.h"
#include "../../chipnomad_lib/synth/sample_voice.h"
#include "../../src/project_utils.h"

#include <cstring>
#include <cstdlib>
#include <vector>

TEST_SUITE("lazy_mode") {

// --- Sentinel semantics (LAZY acts as sliced since chromatic mapping) ----

TEST_CASE("LAZY sentinel acts as sliced for playback") {
  CHECK(sampleActsAsSliced(nullptr) == 0);
  InstrumentSample sample;
  std::memset(&sample, 0, sizeof(sample));
  sample.slice = sampleEncodeSlice(sliceModeLazy, 1);
  CHECK(sampleActsAsSliced(&sample) == 1);
  sample.slice = sampleEncodeSlice(sliceModeLazy, 64);
  CHECK(sampleActsAsSliced(&sample) == 1);
  sample.slice = sampleEncodeSlice(sliceModeEqual, 4);
  CHECK(sampleActsAsSliced(&sample) == 1);
  sample.slice = sampleEncodeSlice(sliceModeAuto, 4);
  CHECK(sampleActsAsSliced(&sample) == 1);
  sample.slice = 0;
  CHECK(sampleActsAsSliced(&sample) == 0);
}

TEST_CASE("LAZY sentinel round-trips through encode/decode") {
  for (uint8_t count = 1; count <= 64; ++count) {
    const uint8_t sentinel = sampleEncodeSlice(sliceModeLazy, count);
    CHECK(sentinel == (uint8_t)(128 + count));
    CHECK(sampleDecodeSliceMode(sentinel) == sliceModeLazy);
    CHECK(sampleDecodeSliceCount(sentinel) == count);
  }
  // Reserved range loads as off
  CHECK(sampleDecodeSliceMode(200) == sliceModeOff);
  CHECK(sampleDecodeSliceCount(200) == 0);
}

// --- sampleSliceInitLazy --------------------------------------------------

TEST_CASE("sampleSliceInitLazy clears bounds and sets a single whole-loop slice") {
  InstrumentSample sample;
  std::memset(&sample, 0, sizeof(sample));
  sample.frameCount = 1000;
  sample.sliceBounds[0] = 100;
  sample.sliceBounds[1] = 500;
  sample.slice = sampleEncodeSlice(sliceModeEqual, 2);

  const uint8_t count = sampleSliceInitLazy(&sample);
  CHECK(count == 1);
  CHECK(sample.slice == sampleEncodeSlice(sliceModeLazy, 1));
  CHECK(sample.sliceBounds[0] == 0);
  CHECK(sample.sliceBounds[1] == 0);
  CHECK(sampleSliceBoundCount(&sample) == 1);
}

// --- sampleSliceInsertAtFrameGapped ---------------------------------------

TEST_CASE("gapped insert places the bound sorted and returns its index") {
  InstrumentSample sample;
  std::memset(&sample, 0, sizeof(sample));
  sample.frameCount = 10000;
  sample.sampleRate = 1000; // minGap = 50 frames
  sample.start = 0;
  sample.end = 255; // full-sample loop region [0, frameCount)
  sample.slice = sampleEncodeSlice(sliceModeLazy, 1);

  // First drop at frame 5000
  int index = sampleSliceInsertAtFrameGapped(&sample, 5000, 50);
  CHECK(index == 1);
  CHECK(sample.sliceBounds[1] == 5000);
  CHECK(sampleDecodeSliceCount(sample.slice) == 2);

  // Drop before it (frame 1000): sorted insert at index 1, old bound shifts
  index = sampleSliceInsertAtFrameGapped(&sample, 1000, 50);
  CHECK(index == 1);
  CHECK(sample.sliceBounds[1] == 1000);
  CHECK(sample.sliceBounds[2] == 5000);
  CHECK(sampleDecodeSliceCount(sample.slice) == 3);

  // Drop between them (frame 3000): index 2
  index = sampleSliceInsertAtFrameGapped(&sample, 3000, 50);
  CHECK(index == 2);
  CHECK(sample.sliceBounds[1] == 1000);
  CHECK(sample.sliceBounds[2] == 3000);
  CHECK(sample.sliceBounds[3] == 5000);
}

TEST_CASE("gapped insert rejects frames too close to existing bounds") {
  InstrumentSample sample;
  std::memset(&sample, 0, sizeof(sample));
  sample.frameCount = 10000;
  sample.sampleRate = 1000;
  sample.start = 0;
  sample.end = 255;
  sample.slice = sampleEncodeSlice(sliceModeLazy, 1);
  REQUIRE(sampleSliceInsertAtFrameGapped(&sample, 5000, 50) == 1);

  // 49 frames away: rejected (gap must be >= minGap)
  CHECK(sampleSliceInsertAtFrameGapped(&sample, 5049, 50) == -1);
  CHECK(sampleSliceInsertAtFrameGapped(&sample, 4951, 50) == -1);
  // Exactly 50 frames away: accepted
  CHECK(sampleSliceInsertAtFrameGapped(&sample, 5050, 50) >= 0);
  CHECK(sampleSliceInsertAtFrameGapped(&sample, 4950, 50) >= 0);
  // Duplicate bound: rejected
  CHECK(sampleSliceInsertAtFrameGapped(&sample, 5000, 50) == -1);
}

TEST_CASE("gapped insert rejects frames too close to the loop start") {
  InstrumentSample sample;
  std::memset(&sample, 0, sizeof(sample));
  sample.frameCount = 10000;
  sample.sampleRate = 1000;
  sample.start = 0;
  sample.end = 255;
  sample.slice = sampleEncodeSlice(sliceModeLazy, 1);

  // Loop start is frame 0; minGap 50 rejects frames 0..49
  CHECK(sampleSliceInsertAtFrameGapped(&sample, 0, 50) == -1);
  CHECK(sampleSliceInsertAtFrameGapped(&sample, 49, 50) == -1);
  CHECK(sampleSliceInsertAtFrameGapped(&sample, 50, 50) >= 0);
}

TEST_CASE("gapped insert respects a non-zero playback start marker") {
  InstrumentSample sample;
  std::memset(&sample, 0, sizeof(sample));
  sample.frameCount = 10000;
  sample.sampleRate = 1000;
  sample.start = 128; // loop starts at frame 5019 (128*9999/255)
  sample.end = 255;
  sample.slice = sampleEncodeSlice(sliceModeLazy, 1);

  const uint32_t loopStart = sampleMarkerToStartFrame(sample.frameCount, sample.start);
  CHECK(loopStart == 5019);
  // Just inside the loop start: rejected
  CHECK(sampleSliceInsertAtFrameGapped(&sample, loopStart + 49, 50) == -1);
  // Far enough in: accepted
  CHECK(sampleSliceInsertAtFrameGapped(&sample, loopStart + 50, 50) >= 0);
  // Before the loop start: rejected
  CHECK(sampleSliceInsertAtFrameGapped(&sample, 100, 50) == -1);
}

TEST_CASE("gapped insert rejects frames at or past the loop end") {
  InstrumentSample sample;
  std::memset(&sample, 0, sizeof(sample));
  sample.frameCount = 10000;
  sample.sampleRate = 1000;
  sample.start = 0;
  sample.end = 255;
  sample.slice = sampleEncodeSlice(sliceModeLazy, 1);

  CHECK(sampleSliceInsertAtFrameGapped(&sample, 10000, 50) == -1);
  // The last valid frame is fine (the last slice just gets tiny)
  CHECK(sampleSliceInsertAtFrameGapped(&sample, 9999, 1) >= 0);
}

TEST_CASE("gapped insert rejects the cap and non-sliced samples") {
  InstrumentSample sample;
  std::memset(&sample, 0, sizeof(sample));
  sample.frameCount = 100000;
  sample.sampleRate = 1000;
  sample.start = 0;
  sample.end = 255;
  sample.slice = sampleEncodeSlice(sliceModeLazy, 1);

  // Fill to the cap: 1 initial + 127 drops
  for (int i = 0; i < 127; ++i) {
    const int index = sampleSliceInsertAtFrameGapped(&sample, (uint32_t)(500 + i * 500), 10);
    REQUIRE(index >= 0);
  }
  CHECK(sampleDecodeSliceCount(sample.slice) == 128);
  // One more: rejected
  CHECK(sampleSliceInsertAtFrameGapped(&sample, 99000, 10) == -1);

  // Not sliced: rejected
  InstrumentSample plain;
  std::memset(&plain, 0, sizeof(plain));
  plain.frameCount = 10000;
  CHECK(sampleSliceInsertAtFrameGapped(&plain, 5000, 10) == -1);
}

// --- Engine: LAZY full-sample playback + playbackFrame() ------------------

namespace {

// Ramp sample: data[i] = i, so the playback position can be read back from
// the rendered output (or checked via the voice cursor directly).
struct EngineSample {
  InstrumentSample s;
  std::vector<int16_t> data;

  void init(uint32_t frames) {
    std::memset(&s, 0, sizeof(s));
    s.frameCount = frames;
    s.channels = 1;
    s.sampleRate = 44100;
    s.start = 0;
    s.end = 255;
    s.speedPercent = 100;
    s.pitch = 0;
    s.filterEnabled = 1;
    s.filterCharacter = 2;
    s.filterMode = 0;
    s.filterSlope24dB = 0;
    s.filterCutoffHz = FILTER_CUTOFF_MAX_HZ;
    s.filterResonance = 0;
    s.attack = 0;
    s.decay = 0;
    s.sustain = 255;
    s.release = 0;
    s.envelopeShape = 0x80;
    data.resize(frames);
    for (uint32_t i = 0; i < frames; ++i) data[i] = (int16_t)(i % 32768);
    s.data = data.data();
  }
};

struct LazyEngine {
  ChipNomadState* state = chipnomadCreate();

  // The sample instrument must exist BEFORE chipnomadInitChips: InitChips
  // copies the project into the audio snapshot, and updateSampleVoices
  // kills voices whose instrument is not a Sample in that snapshot.
  LazyEngine(const InstrumentSample& sample, uint8_t instrument) {
    projectInitAY(&state->project);
    state->project.trackVolume[0] = 100;
    state->project.trackVolume[1] = 0;
    state->project.trackVolume[2] = 0;
    state->project.trackVolume[3] = 0;
    setSampleInstrument(instrument, sample);
    // The sample data buffer is owned by the fixture (std::vector), not by
    // the project: without this, chipnomadDestroy -> projectFree frees the
    // shared data pointer and the vector destructor frees it again.
    state->ownsProjectResources = 0;
    chipnomadInitChips(state, 44100, nullptr);
  }
  ~LazyEngine() { chipnomadDestroy(state); }

  void setSampleInstrument(uint8_t instrument, const InstrumentSample& sample) {
    Instrument& inst = state->project.instruments[instrument];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);
    inst.volume = 255;
    inst.chip.sample = sample; // copies the struct; data pointer shared
  }

  void startPreview(uint8_t instrument) {
    // Root note = zero pitch offset (same as the instrument screen preview)
    chipnomadQueuePlaybackPreviewNote(state, 0, state->project.pitchTable.octaveSize * 4, instrument);
  }

  void render(int frames) {
    std::vector<float> buffer((size_t)frames * 2);
    chipnomadRender(state, buffer.data(), frames);
  }
};

}  // namespace

TEST_CASE("Live preview FX change pan without restarting or accumulating volume") {
  EngineSample sample;
  sample.init(44100);
  LazyEngine engine(sample.s,0);
  engine.startPreview(0);
  engine.render(1764);
  auto& track=engine.state->playbackState.tracks[0];
  auto* voice=engine.state->sampleVoices[0][0];
  double start=voice->playbackFrame();
  CHECK_FALSE(chipnomadQueueLiveFX(engine.state,0,-1,0,0,{fxTBL,1}));
  REQUIRE(chipnomadQueueLiveFX(engine.state,0,-1,0,0,{fxPAN,200}));
  REQUIRE(chipnomadQueueLiveFX(engine.state,0,-1,0,0,{fxVOL,2}));
  REQUIRE(chipnomadQueueLiveFX(engine.state,0,-1,0,0,{fxVOL,3}));
  engine.render(1764);
  CHECK(track.note.fx[fxPAN].fxValue==200);
  CHECK(track.note.fx[fxVOL].acc==3);
  CHECK(voice->playbackFrame()>start+1500);
  REQUIRE(chipnomadQueueLiveFX(engine.state,0,0,0,1,{fxPAN,40}));
  engine.render(1764);
  CHECK(track.note.fx[fxPAN].fxValue==200);
}

TEST_CASE("Live preview FX target only the sounding song step") {
  EngineSample sample;
  sample.init(44100);
  LazyEngine engine(sample.s,0);
  auto& p=engine.state->project;
  p.song[0][0]=0;
  p.chains[0].rows[0].phrase=0;
  auto& row=p.phrases[0].rows[0];
  row.note=48;
  row.instrument=0;
  row.volume=100;
  REQUIRE(chipnomadQueueProjectRefresh(engine.state));
  REQUIRE(chipnomadQueuePlaybackStartSong(engine.state,0,0,0));
  engine.render(1764);
  auto& track=engine.state->playbackState.tracks[0];
  REQUIRE(chipnomadQueueLiveFX(engine.state,0,0,0,0,{fxPAN,200}));
  REQUIRE(chipnomadQueueLiveFX(engine.state,0,0,0,1,{fxPAN,20}));
  engine.render(1764);
  CHECK(track.note.fx[fxPAN].fxValue==200);
}

TEST_CASE("Live sample edits keep the incoming waveform moving through the transition") {
  EngineSample sample;
  sample.init(16384);
  for (size_t i=0;i<sample.data.size();++i)
    sample.data[i]=int16_t(12000*std::sin(i*.18));
  for (bool ambr : {false,true}) for (int model : {0,1,2,3,4,5,6}) {
    sample.s.ambrResonance=ambr;
    CAPTURE(ambr);
    CAPTURE(model);
    sample.s.filterCharacter=model;
    auto play=[&](float gain,bool change) {
      SampleVoice voice;
      voice.init(44100);
      auto set=[&](float level) {
        voice.configure(&sample.s,0,level,100,0,255,0,1600,112);
      };
      set(change ? .5f : gain);
      voice.noteOn();
      std::vector<float> out(4096);
      voice.render(out.data(),2048);
      if (change) {
        voice.bridgeLiveEdit(32);
        voice.bridgeLiveEdit(32); // two commands in the same tick
        set(gain);
      }
      voice.render(out.data(),77);
      voice.render(out.data()+154,2048-77);
      CHECK(voice.playbackFrame()==4096);
      return out;
    };
    const auto old=play(.5f,false), target=play(.75f,false), edit=play(.75f,true);
    double maxError=0;
    for (size_t i=0;i<edit.size();++i) {
      const auto lo=std::min(old[i],target[i]), hi=std::max(old[i],target[i]);
      REQUIRE(std::isfinite(edit[i]));
      maxError=std::max(maxError,double(std::max(lo-edit[i],edit[i]-hi)));
    }
    CHECK(maxError<1e-6);
    CHECK(std::equal(edit.begin()+530,edit.end(),target.begin()+530));
    CHECK(old==play(.5f,true));
  }
}

TEST_CASE("One step live FX adjustments avoid large deviations on sustained audio") {
  EngineSample sample;
  sample.init(44100);
  for (size_t i=0;i<sample.data.size();++i)
    sample.data[i]=int16_t(10000*std::sin(i*.057));
  for (auto id : {fxSVL,fxSCF,fxSRS}) {
    CAPTURE(id);
    auto play=[&](bool change) {
      LazyEngine engine(sample.s,0);
      auto* state=engine.state;
      auto& p=state->project;
      p.tickRate=32;
      p.song[0][0]=0;
      p.chains[0].rows[0].phrase=0;
      auto& row=p.phrases[0].rows[0];
      row.note=48; row.instrument=0; row.volume=100;
      const uint8_t level=id==fxSRS?96:180;
      row.fx[0]={id,level};
      if (id==fxSRS) row.fx[1]={fxSCF,128};
      REQUIRE(chipnomadQueueProjectRefresh(state));
      REQUIRE(chipnomadQueuePlaybackStartSong(state,0,0,1));
      engine.render(8820);
      std::vector<float> out(2*8820);
      for (int i=0;i<6;i++) {
        if (change) REQUIRE(chipnomadQueueLiveFX(state,0,0,0,0,{id,uint8_t(level+1-i%2)}));
        chipnomadRender(state,out.data()+i*2940,1470);
      }
      return out;
    };
    auto ref=play(false), adjusted=play(true);
    double diff=0,power=0;
    for (size_t i=0;i<ref.size();i++) {
      const double d=ref[i]-adjusted[i];
      diff+=d*d;
      power+=ref[i]*ref[i];
    }
    REQUIRE(power>0.);
    CHECK(diff>0.);
    CHECK(diff<power*.001);
  }
}

TEST_CASE("Track FX change a playing sample without retriggering or affecting other tracks") {
  EngineSample sample;
  sample.init(88200);
  for (size_t i=0;i<sample.data.size();++i)
    sample.data[i]=int16_t(12000*std::sin(i*.047));
  for (int module : {insertSaturation,insertBitcrusher}) {
    auto play=[&](int track) {
      LazyEngine engine(sample.s,0);
      auto* state=engine.state;
      auto& p=state->project;
      p.tickRate=32;
      p.song[0][0]=0;
      p.chains[0].rows[0].phrase=0;
      auto& row=p.phrases[0].rows[0];
      row.note=48; row.instrument=0; row.volume=100;
      auto& fx=p.trackInserts[track][0];
      insertSelect(&fx,module);
      insertEdit(&fx,0,module==insertSaturation?255:0);
      insertEdit(&fx,3,0);
      REQUIRE(chipnomadQueueProjectRefresh(state));
      REQUIRE(chipnomadQueuePlaybackStartSong(state,0,0,1));
      engine.render(8820);
      auto* voice=state->sampleVoices[0][0];
      const double before=voice->playbackFrame();
      REQUIRE(before>8000);
      insertEdit(&fx,3,255);
      REQUIRE(chipnomadQueueProjectRefresh(state));
      std::vector<float> out(44100);
      for (int i=0;i<22050;i+=128) chipnomadRender(state,out.data()+i*2,std::min(128,22050-i));
      CHECK(voice->playbackFrame()>before+21000);
      return out;
    };
    auto dry=play(1), wet=play(0);
    double diff=0;
    for (size_t i=0;i<wet.size();++i) diff+=std::abs(wet[i]-dry[i]);
    CHECK(diff>1.);
    CHECK(dry==play(2));
  }
}

TEST_CASE("Live sends, filter and level change a sustained sample before the next loop without restarting") {
  EngineSample sample;
  sample.init(88200);
  for (size_t i=0;i<sample.data.size();++i)
    sample.data[i]=int16_t(12000*std::sin(i*.047));
  for (auto id : {fxDSN,fxRSN,fxSVL,fxSCF,fxSRS}) for (bool preview : {false,true}) {
    CAPTURE(id);
    CAPTURE(preview);
    auto play=[&](bool change) {
      LazyEngine engine(sample.s,0);
      auto* state=engine.state;
      auto& p=state->project;
      p.tickRate=32;
      p.song[0][0]=0;
      p.chains[0].rows[0].phrase=0;
      auto& row=p.phrases[0].rows[0];
      row.note=48; row.instrument=0; row.volume=100;
      row.fx[0]={id,0};
      p.delayTicks=3;
      REQUIRE(chipnomadQueueProjectRefresh(state));
      if (preview) REQUIRE(chipnomadQueuePlaybackStartPhraseRow(state,0,&row));
      else REQUIRE(chipnomadQueuePlaybackStartSong(state,0,0,1));
      engine.render(8820);
      auto* voice=state->sampleVoices[0][0];
      const double before=voice->playbackFrame();
      REQUIRE(before>8000);
      REQUIRE(chipnomadQueueLiveFX(state,0,preview?-1:0,0,0,{id,uint8_t(change?255:0)}));
      // Wrong mode and wrong step must never reach this voice.
      REQUIRE(chipnomadQueueLiveFX(state,0,preview?0:-1,0,0,{id,82}));
      if (!preview) REQUIRE(chipnomadQueueLiveFX(state,0,0,0,1,{id,72}));
      std::vector<float> out(44100);
      for (int i=0;i<22050;i+=128) chipnomadRender(state,out.data()+i*2,std::min(128,22050-i));
      CHECK(voice->playbackFrame()>before+21000);
      CHECK(state->playbackState.tracks[0].note.fx[id].fxValue==(change?255:0));
      CHECK(row.fx[0].value==0); // queue never writes the editor project
      return out;
    };
    const auto dry=play(false), wet=play(true);
    double diff=0;
    for (size_t i=0;i<wet.size();++i) diff+=std::abs(wet[i]-dry[i]);
    CHECK(diff>1.);
  }
}

TEST_CASE("Sample FX follow Clear, replacement, duplicate columns and Undo on the held step") {
  EngineSample sample;
  sample.init(88200);
  sample.s.filterEnabled=0;
  LazyEngine engine(sample.s,0);
  auto* state=engine.state;
  auto& p=state->project;
  p.song[0][0]=0;
  p.chains[0].rows[0].phrase=0;
  auto& row=p.phrases[0].rows[0];
  row.note=48; row.instrument=0; row.volume=100;
  row.fx[0]={fxSCF,130};
  auto publish=[&] {
    REQUIRE(chipnomadQueueProjectRefresh(state));
    engine.render(1764);
  };
  REQUIRE(chipnomadQueuePlaybackStartSong(state,0,0,1));
  publish();
  auto& fx=state->playbackState.tracks[0].note.fx;
  REQUIRE(fx[fxSCF].isOn);
  row.fx[2]={fxSCF,47}; publish();
  CHECK(fx[fxSCF].fxValue==47);
  row.fx[2]={fxSRS,122}; publish();
  CHECK(fx[fxSCF].fxValue==130);
  CHECK(fx[fxSRS].fxValue==122);
  row.fx[2]={fxSVL,23}; publish();
  CHECK_FALSE(fx[fxSRS].isOn);
  CHECK(fx[fxSVL].fxValue==23);
  row.fx[2]={FX_ID_EMPTY,0}; publish();
  CHECK_FALSE(fx[fxSVL].isOn);
  CHECK(fx[fxSCF].isOn);
  row.fx[0]={FX_ID_EMPTY,0}; publish();
  CHECK_FALSE(fx[fxSCF].isOn);
  row.fx[0]={fxSCF,130}; publish();
  CHECK(fx[fxSCF].isOn);
  CHECK(fx[fxSCF].fxValue==130);
  CHECK(state->sampleVoices[0][0]->playbackFrame()>11000);
}

TEST_CASE("Live sample level bridges a sudden jump without resetting the cursor") {
  EngineSample sample;
  sample.init(44100);
  std::fill(sample.data.begin(),sample.data.end(),12000);
  sample.s.filterEnabled=0;
  LazyEngine engine(sample.s,0);
  auto* s=engine.state;
  auto& row=s->project.phrases[0].rows[0];
  row.note=48; row.instrument=0; row.volume=100;
  row.fx[0]={fxSVL,0};
  REQUIRE(chipnomadQueuePlaybackStartPhraseRow(s,0,&row));
  engine.render(3528);
  for (int n : {255,0}) {
    REQUIRE(chipnomadQueueLiveFX(s,0,-1,0,0,{fxSVL,uint8_t(n)}));
    std::vector<float> out(2*3528);
    for (int i=0;i<3528;i+=37) chipnomadRender(s,out.data()+i*2,std::min(37,3528-i));
    float jump=0,peak=0;
    for (size_t i=2;i<out.size();++i) {
      jump=std::max(jump,std::abs(out[i]-out[i-2]));
      peak=std::max(peak,std::abs(out[i]));
    }
    REQUIRE(peak>.01f);
    CHECK(jump<peak*.04f);
    CHECK((std::abs(out.back())>.01f)==(n==255));
  }
}

TEST_CASE("Live send snapshot follows replacement, duplicate columns, clear and undo") {
  EngineSample sample;
  sample.init(88200);
  LazyEngine engine(sample.s,0);
  auto* state=engine.state;
  auto& p=state->project;
  p.song[0][0]=0; p.chains[0].rows[0].phrase=0;
  auto& row=p.phrases[0].rows[0];
  row.note=48; row.instrument=0; row.volume=100;
  row.fx[0]={fxDSN,73};
  auto publish=[&] {
    REQUIRE(chipnomadQueueProjectRefresh(state));
    engine.render(1764);
  };
  REQUIRE(chipnomadQueuePlaybackStartSong(state,0,0,1));
  publish();
  auto& note=state->playbackState.tracks[0].note;
  REQUIRE(note.fx[fxDSN].isOn);
  row.fx[2]={fxDSN,201}; publish();
  CHECK(note.fx[fxDSN].fxValue==201);
  row.fx[2]={fxRSN,88}; publish();
  CHECK(note.fx[fxDSN].fxValue==73);
  CHECK(note.fx[fxRSN].fxValue==88);
  row.fx[0]={FX_ID_EMPTY,0}; publish();
  CHECK_FALSE(note.fx[fxDSN].isOn);
  CHECK(note.fx[fxRSN].isOn);
  row.fx[0]={fxDSN,73}; publish();
  CHECK(note.fx[fxDSN].isOn);
  CHECK(note.fx[fxDSN].fxValue==73);
  CHECK_FALSE(state->playbackState.tracks[1].note.fx[fxDSN].isOn);
}

TEST_CASE("Rhythm edits during sample playback sound like committed values without restarting") {
  EngineSample sample;
  sample.init(44100);
  enum Mode { original, live, committed, cancelled };
  auto render=[&](Mode mode,touch::Batch b) {
    LazyEngine engine(sample.s,0);
    auto* state=engine.state;
    auto& p=state->project;
    p.song[0][0]=0;
    p.chains[0].rows[0].phrase=0;
    for (int i:{0,1,2}) {
      auto& row=p.phrases[0].rows[i];
      row.note=48; row.instrument=0; row.volume=80;
    }
    touch::RhythmPreview edit(p,0,0,b);
    if (mode==committed) {
      b.setGroove(p.grooveSettings,0);
      b.apply(p.phrases[0].rows,p.pitchTable.length);
    }
    REQUIRE(chipnomadQueueProjectRefresh(state));
    REQUIRE(chipnomadQueuePlaybackStartSong(state,0,0,1));
    std::vector<float> out(2*20000);
    chipnomadRender(state,out.data(),882);
    if (mode==live || mode==cancelled) {
      REQUIRE(chipnomadQueueRhythmPreview(state,0,edit.phrase,edit.groove));
    }
    chipnomadRender(state,out.data()+2*882,882);
    if (mode==cancelled) REQUIRE(chipnomadQueueProjectRefresh(state));
    for (int pos=1764;pos<20000;pos+=512)
      chipnomadRender(state,out.data()+2*pos,std::min(512,20000-pos));
    return out;
  };
  touch::Batch b;
  b.mask=6; b.delta=-2; b.jitter=2; b.velocity=20;
  const auto dry=render(original,b);
  for (auto op:{touch::BatchOp::timing,touch::BatchOp::humanize,touch::BatchOp::swing}) {
    b.op=op;
    if (op==touch::BatchOp::swing) { b.scope=1; b.amount=67; }
    const auto wet=render(live,b);
    CHECK(bool(wet!=dry));
    CHECK(bool(wet==render(committed,b)));
    CHECK(bool(dry==render(cancelled,b)));
  }
}

TEST_CASE("EQ preview follows a held sample at all three stages and respects the selection") {
  EngineSample sample;
  sample.init(88000);
  for (int i=0;i<88000;i++) sample.data[i]=2500*std::sin(6.28318530718*1000*i/44100);
  LazyEngine engine(sample.s,0);
  auto* s=engine.state;
  auto& p=s->project;
  p.song[0][0]=0;
  p.chains[0].rows[0].phrase=0;
  auto& row=p.phrases[0].rows[0];
  row.note=48; row.instrument=0; row.volume=100;
  REQUIRE(chipnomadQueueProjectRefresh(s));
  REQUIRE(chipnomadQueuePlaybackStartSong(s,0,0,1));
  float audio[1764];
  auto energy=[&]() {
    for (int i=0;i<3;i++) chipnomadRender(s,audio,882);
    double sum=0;
    for (float v:audio) sum+=v*v;
    return sum;
  };
  double dry=energy();
  REQUIRE(dry>0);
  CHECK(chipnomadReadSpectrum(s)==nullptr);
  EQPreview edit;
  instrumentEQDefaults(&edit.eq);
  edit.eq.bands[1].gain=12;
  edit.target=0;
  edit.steps=1;
  double cursor=s->sampleVoices[0][0]->playbackFrame();
  for (auto scope:{EQPreview::note,EQPreview::instrument,EQPreview::master}) {
    edit.scope=scope;
    edit.bypass=false;
    chipnomadQueueEQPreview(s,edit);
    CHECK(energy()/dry==doctest::Approx(3.981).epsilon(.035));
    CHECK(s->sampleVoices[0][0]->playbackFrame()>cursor);
    cursor=s->sampleVoices[0][0]->playbackFrame();
    edit.bypass=true;
    chipnomadQueueEQPreview(s,edit);
    CHECK(energy()/dry==doctest::Approx(1).epsilon(.02));
    REQUIRE(chipnomadReadSpectrum(s)!=nullptr);
    CHECK(chipnomadReadSpectrum(s)==nullptr);
    CHECK(row.noteEQ.gain[1]==0);
    CHECK(p.masterEQ.bands[1].gain==0);
  }
  edit.scope=EQPreview::note;
  edit.bypass=false;
  edit.steps=4;
  chipnomadQueueEQPreview(s,edit);
  CHECK(energy()/dry==doctest::Approx(1).epsilon(.02));
  edit.steps=1;
  chipnomadQueueEQPreview(s,edit);
  CHECK(energy()>dry*3.5);
  chipnomadQueueEQPreview(s,{});
  CHECK(energy()/dry==doctest::Approx(1).epsilon(.02));
  // Apply while the same long note is still sounding, then undo.
  chipnomadQueueEQPreview(s,edit);
  energy();
  row.noteEQ.gain[1]=12;
  REQUIRE(chipnomadQueueProjectRefresh(s));
  chipnomadQueueEQPreview(s,{});
  CHECK(energy()>dry*3.5);
  row.noteEQ.gain[1]=0;
  REQUIRE(chipnomadQueueProjectRefresh(s));
  CHECK(energy()/dry==doctest::Approx(1).epsilon(.02));
}

TEST_CASE("Groove swing scopes combine with earlier and later offsets") {
  for (int scope=0;scope<3;scope++) {
    EngineSample sample;
    sample.init(44100);
    LazyEngine engine(sample.s,0);
    auto& p=engine.state->audioProject;
    p.song[0][0]=0;
    p.chains[0].rows[0].phrase=0;
    auto& row=p.phrases[0].rows[1];
    row.note=48; row.instrument=0; row.volume=100;
    row.timing=scope-1;
    if (scope==0) p.grooveSettings.global=67;
    if (scope==1) p.grooveSettings.track[0]=67;
    if (scope==2) row.swing=67;
    auto& state=engine.state->playbackState;
    playbackStartSong(&state,0,0,0);
    for (int tick=0;tick<12;tick++) {
      playbackNextFrame(engine.state);
      auto& track=state.tracks[0];
      CHECK(bool(track.note.noteTriggered)==(tick==8+row.timing));
      track.note.noteTriggered=0;
    }
  }
}
TEST_CASE("Groove and three EQ levels survive project reload") {
  auto* state=chipnomadCreate();
  auto& p=state->project;
  projectInitAY(&p);
  auto& row=p.phrases[0].rows[1];
  row.note=48; row.instrument=0; row.volume=100;
  row.swing=159; row.timing=-2;
  row.noteEQ.hz[1]=750; row.noteEQ.gain[1]=-9;
  row.noteEQ.q[0]=24; row.noteEQ.q[1]=54; row.noteEQ.q[2]=96;
  p.phrases[0].rows[2]=row;
  auto& legacy=p.phrases[0].rows[2];
  legacy.noteEQ.q[0]=legacy.noteEQ.q[1]=legacy.noteEQ.q[2]=0;
  p.grooveSettings.track[4]=64;
  p.grooveSettings.global=60;
  p.grooveSettings.masterBypass=1;
  p.masterEQ.bands[2].gain=5;
  getInstrumentFunctions(InstrumentType::Sample).init(&p.instruments[0]);
  p.instruments[0].eq=20;
  p.eqBanks[20].bands[0].gain=8;
  p.instruments[0].eqBypass=1;
  const char* path="build/tests/groove2.cct";
  REQUIRE(projectSave(&p,path)==0);
  projectInitAY(&p);
  REQUIRE(projectLoad(&p,path)==0);
  CHECK(row.swing==159); CHECK(row.timing==-2);
  CHECK(row.noteEQ.hz[1]==750); CHECK(row.noteEQ.gain[1]==-9);
  CHECK(row.noteEQ.q[0]==24); CHECK(row.noteEQ.q[1]==54); CHECK(row.noteEQ.q[2]==96);
  CHECK(legacy.noteEQ.q[1]==0); CHECK(legacy.noteEQ.gain[1]==-9); CHECK(legacy.timing==-2);
  CHECK(p.grooveSettings.global==60); CHECK(p.grooveSettings.track[4]==64);
  CHECK(p.grooveSettings.masterBypass==1);
  CHECK(p.masterEQ.bands[2].gain==5);
  CHECK(p.instruments[0].eqBypass==1); CHECK(p.eqBanks[20].bands[0].gain==8);
  chipnomadDestroy(state);
  std::remove(path);
}

TEST_CASE("Groove rendered Note Instrument Master EQ attenuate and bypass independently") {
  auto energy=[](int layer,bool bypass) {
    EngineSample sample; sample.init(44100);
    for (int i=0;i<44100;i++) sample.data[i]=6000*std::sin(i*6.2831853/44.1);
    sample.s.filterEnabled=0;
    LazyEngine engine(sample.s,0);
    auto& p=engine.state->audioProject;
    PhraseRow row{};
    row.instrument=0; row.note=48; row.volume=100;
    for (auto& fx:row.fx) fx={FX_ID_EMPTY,0};
    if (layer==3 && !bypass) row.fx[0]={fxSCF,10};
    if (layer==0) {
      row.noteEQ.hz[1]=1000; row.noteEQ.gain[1]=-24; row.noteEQ.bypass=bypass;
    } else if (layer==1) {
      p.instruments[0].eq=0; p.instruments[0].eqBypass=bypass;
      p.eqBanks[0].bands[1].gain=-24;
    } else if (layer==2) {
      p.masterEQ.bands[1].gain=-24; p.grooveSettings.masterBypass=bypass;
    }
    chipnomadQueuePlaybackStartPhraseRow(engine.state,0,&row);
    engine.render(1764);
    std::vector<float> audio(3528);
    chipnomadRender(engine.state,audio.data(),1764);
    double sum=0;
    for (float v:audio) sum+=v*v;
    return sum;
  };
  double dry=energy(-1,false);
  REQUIRE(dry>0);
  for (int layer=0;layer<4;layer++) {
    CAPTURE(layer);
    CHECK(energy(layer,false)<dry*.15);
    CHECK(energy(layer,true)==doctest::Approx(dry));
  }
}

TEST_CASE("Timing moves the note up to five ticks and keeps the playhead on grid") {
  for (int timing=-5;timing<=5;++timing) {
    EngineSample sample;
    sample.init(44100);
    LazyEngine engine(sample.s,0);
    auto& p=engine.state->audioProject;
    p.song[0][0]=0;
    p.chains[0].rows[0].phrase=0;
    p.grooves[0].speed[0]=p.grooves[0].speed[1]=6;
    auto& row=p.phrases[0].rows[1];
    row.note=48;
    row.instrument=0;
    row.volume=100;
    row.timing=timing;
    auto& state=engine.state->playbackState;
    playbackStartSong(&state,0,0,0);
    int triggers=0;
    for (int tick=0;tick<12;tick++) {
      playbackNextFrame(engine.state);
      auto& track=state.tracks[0];
      CHECK(track.phraseRow==tick/6);
      if (track.note.noteTriggered) {
        ++triggers;
        CHECK(tick==6+timing);
        track.note.noteTriggered=0;
      }
    }
    CHECK(triggers==1);
  }
}

TEST_CASE("Timing anticipates step one exactly once across phrase, chain and song boundaries") {
  for (int mode=0;mode<5;mode++) {
    EngineSample sample;
    sample.init(44100);
    LazyEngine engine(sample.s,0);
    auto& p=engine.state->audioProject;
    p.song[0][0]=0;
    p.chains[0].rows[0].phrase=0;
    if (mode==1) p.chains[0].rows[1].phrase=1;
    if (mode==2) { p.song[1][0]=1; p.chains[1].rows[0].phrase=1; }
    for (int i=0;i<2;++i) {
      auto& row=p.phrases[i].rows[0];
      row.note=48+i; row.instrument=0; row.volume=100; row.timing=-3;
    }
    auto& state=engine.state->playbackState;
    if (mode==3) playbackStartPhrase(&state,0,0,0,1);
    else playbackStartSong(&state,0,0,mode!=4);
    for (int tick=0;tick<102;++tick) {
      playbackNextFrame(engine.state);
      auto& t=state.tracks[0];
      CHECK(bool(t.note.noteTriggered)==(tick==0 || (tick==93 && mode!=4)));
      if (tick==93 && mode!=4) {
        CHECK(t.phraseRow==15);
        CHECK(t.liveSong==(mode==2));
        CHECK(t.liveChain==(mode==1));
      }
      t.note.noteTriggered=0;
    }
  }
}

TEST_CASE("Timing keeps adjacent delayed and early notes in order") {
  EngineSample sample;
  sample.init(44100);
  LazyEngine engine(sample.s,0);
  auto& p=engine.state->audioProject;
  p.song[0][0]=0;
  p.chains[0].rows[0].phrase=0;
  p.grooves[0].speed[0]=p.grooves[0].speed[1]=6;
  for (int i=0;i<2;++i) {
    auto& row=p.phrases[0].rows[i];
    row.note=48+i;
    row.instrument=0;
    row.volume=100;
    row.timing=i ? -3:3;
  }
  auto& state=engine.state->playbackState;
  playbackStartSong(&state,0,0,0);
  for (int tick=0;tick<12;++tick) {
    playbackNextFrame(engine.state);
    auto& track=state.tracks[0];
    CHECK(bool(track.note.noteTriggered)==(tick==3 || tick==4));
    track.note.noteTriggered=0;
  }
}

TEST_CASE("Live preview changes filter and pitch without restarting the sample") {
  EngineSample sample;
  sample.init(44100);
  for (int i=0;i<44100;i++) sample.data[i]=i%16<8?12000:-12000;
  LazyEngine engine(sample.s,0);
  Instrument source=engine.state->project.instruments[0];
  engine.startPreview(0);
  auto energy=[&]() {
    std::vector<float> audio(2*1764);
    chipnomadRender(engine.state,audio.data(),1764);
    double sum=0;
    for (float v : audio) sum+=v*v;
    return sum;
  };
  engine.render(1764);
  double before=energy();
  REQUIRE(before>0);
  auto* voice=engine.state->sampleVoices[0][0];
  double start=voice->playbackFrame();
  source.chip.sample.filterCutoffHz=100;
  REQUIRE(publishPreviewControls(engine.state,source));
  engine.render(1764);
  CHECK(energy()<before*0.1);
  CHECK(voice->playbackFrame()>start+3400);
  source.chip.sample.filterEnabled=0;
  source.chip.sample.pitch=12;
  REQUIRE(publishPreviewControls(engine.state,source));
  engine.render(1764);
  start=voice->playbackFrame();
  CHECK(energy()>before*0.3);
  CHECK(voice->playbackFrame()>start+3400);
  source.chip.sample.speedPercent=130;
  source.chip.sample.speedAlgorithm=1;
  source.chip.sample.stretchMode=7;
  REQUIRE(publishPreviewControls(engine.state,source));
  engine.render(1764);
  const auto& live=engine.state->audioProject.instruments[0].chip.sample;
  CHECK(live.speedPercent==130);
  CHECK(live.speedAlgorithm==1);
  CHECK(live.stretchMode==7);
  CHECK(voice->active());
  source.chip.sample.data=nullptr;
  CHECK_FALSE(publishPreviewControls(engine.state,source));
}

TEST_CASE("Sample fine tuning adds cents to the instrument pitch") {
  auto position=[](int semitones,int cents) {
    EngineSample sample;
    sample.init(44100);
    sample.s.pitch=semitones;
    sample.s.fineTune=cents;
    LazyEngine engine(sample.s,0);
    engine.startPreview(0);
    engine.render(882);
    return engine.state->sampleVoices[0][0]->playbackFrame();
  };
  double root=position(0,0);
  REQUIRE(root>700);
  CHECK(position(0,50)/root==doctest::Approx(1.02930224).epsilon(0.001));
  CHECK(position(1,-50)/root==doctest::Approx(1.02930224).epsilon(0.001));
}

TEST_CASE("LAZY preview maps notes to slices like EQUAL") {
  EngineSample sample;
  sample.init(44100); // 1 second
  // A mid-sample bound that distinguishes the slices
  sample.s.slice = sampleEncodeSlice(sliceModeLazy, 2);
  sample.s.sliceBounds[0] = 0;
  sample.s.sliceBounds[1] = 44100 / 2;

  LazyEngine engine(sample.s, 0);
  // Note 0 (C-0) selects slice 0: LAZY slices map chromatically now.
  chipnomadQueuePlaybackPreviewNote(engine.state, 0, 0, 0);
  engine.render(882);

  const PlaybackStatus* status = chipnomadGetPlaybackStatus(engine.state);
  CHECK(status->tracks[0].mode == PlaybackMode::phraseRow);
  CHECK(status->isPlaying == 1);
  CHECK(status->tracks[0].note.instrument == 0);

  SampleVoice* voice = engine.state->sampleVoices[0][0];
  REQUIRE(voice->active());
  // Slice 0 starts at bound 0, so the cursor sits at the loop start.
  const double pos = voice->playbackFrame();
  CHECK(pos < 1000.0);
  CHECK(pos >= 0.0);
}

TEST_CASE("LAZY full-sample preview (sliceBypass) ignores slice bounds") {
  EngineSample sample;
  sample.init(44100); // 1 second
  sample.s.slice = sampleEncodeSlice(sliceModeLazy, 2);
  sample.s.sliceBounds[0] = 0;
  sample.s.sliceBounds[1] = 44100 / 2;

  LazyEngine engine(sample.s, 0);
  // Note 1 would select slice 1 (bound 22050); the kStartPhraseRowFull
  // bypass must ignore slice mapping and play the whole region instead.
  PhraseRow row;
  std::memset(&row, 0, sizeof(row));
  row.note = engine.state->project.pitchTable.octaveSize * 4 + 1;
  row.instrument = 0;
  row.volume = PHRASE_VOLUME_MAX;
  chipnomadQueuePlaybackStartPhraseRowFull(engine.state, 0, &row);
  engine.render(882);

  const PlaybackStatus* status = chipnomadGetPlaybackStatus(engine.state);
  CHECK(status->tracks[0].mode == PlaybackMode::phraseRow);
  CHECK(status->isPlaying == 1);

  SampleVoice* voice = engine.state->sampleVoices[0][0];
  REQUIRE(voice->active());
  // The bypassed voice starts at the loop start (frame 0), NOT at the
  // slice bound.
  const double pos = voice->playbackFrame();
  CHECK(pos < 1000.0);
  CHECK(pos >= 0.0);
}

TEST_CASE("LAZY full-sample preview plays at original pitch regardless of note") {
  // Regression: the preview row used the first sequencer note mapped to the
  // instrument (e.g. C-0 = 0), and with sliceBypass the engine applied the
  // full note-to-root delta (root = C-4), stretching the sample 4 octaves
  // down. The bypass must ignore the note entirely: the sample plays at its
  // original pitch and speed.
  EngineSample sample;
  sample.init(44100); // 1 second
  sample.s.slice = sampleEncodeSlice(sliceModeLazy, 2);
  sample.s.sliceBounds[0] = 0;
  sample.s.sliceBounds[1] = 44100 / 2;

  // C-0 (note 0) is 4 octaves below the root: without the fix the voice
  // would advance at 1/16 speed and stay near frame 0.
  LazyEngine engine(sample.s, 0);
  PhraseRow row;
  std::memset(&row, 0, sizeof(row));
  row.note = 0;
  row.instrument = 0;
  row.volume = PHRASE_VOLUME_MAX;
  chipnomadQueuePlaybackStartPhraseRowFull(engine.state, 0, &row);
  engine.render(882);

  const PlaybackStatus* status = chipnomadGetPlaybackStatus(engine.state);
  CHECK(status->tracks[0].mode == PlaybackMode::phraseRow);
  CHECK(status->isPlaying == 1);

  SampleVoice* voice = engine.state->sampleVoices[0][0];
  REQUIRE(voice->active());
  // Original speed: one tick (882 frames) advances the cursor by ~882
  // frames. At the buggy 1/16 speed it would sit below ~60.
  const double pos = voice->playbackFrame();
  CHECK(pos > 700.0);
  CHECK(pos < 1100.0);
}

TEST_CASE("notes past the slice count wrap around") {
  // Regression: notes >= sliceCount used to clamp to the last slice, so a
  // phrase playing D-5..A-5 over a 4-slice chop kept retriggering the last
  // slice. The mapping now wraps (note % count).
  EngineSample sample;
  sample.init(44100);
  sample.s.slice = sampleEncodeSlice(sliceModeEqual, 4);
  sample.s.sliceBounds[0] = 0;
  sample.s.sliceBounds[1] = 11025;
  sample.s.sliceBounds[2] = 22050;
  sample.s.sliceBounds[3] = 33075;

  LazyEngine engine(sample.s, 0);
  // Retrigger notes 4..7 back to back: each wraps to slice note % 4. (No
  // StopPreview between notes: the stop render exits before rendering any
  // frames, leaving the next render to burn the pending tick as silence and
  // delaying the next preview command by one render.)
  for (int note = 4; note < 8; ++note) {
    chipnomadQueuePlaybackPreviewNote(engine.state, 0, note, 0);
    engine.render(882);
    SampleVoice* voice = engine.state->sampleVoices[0][0];
    REQUIRE(voice->active());
    const double pos = voice->playbackFrame();
    const double bound = 11025.0 * (note % 4);
    // One tick (882 frames at step 1.0) has played past the slice bound.
    CHECK(pos >= bound);
    CHECK(pos < bound + 2000.0);
  }

  // High keyboard notes (D-5 = 62) also wrap: 62 % 4 = 2
  const int octaveSize = engine.state->project.pitchTable.octaveSize;
  chipnomadQueuePlaybackPreviewNote(engine.state, 0, octaveSize * 5 + 2, 0);
  engine.render(882);
  SampleVoice* voice = engine.state->sampleVoices[0][0];
  REQUIRE(voice->active());
  const double pos = voice->playbackFrame();
  CHECK(pos >= 22050.0);
  CHECK(pos < 24000.0);
}

TEST_CASE("EQUAL preview starts at the selected slice bound") {
  EngineSample sample;
  sample.init(44100);
  sample.s.slice = sampleEncodeSlice(sliceModeEqual, 2);
  sample.s.sliceBounds[0] = 0;
  sample.s.sliceBounds[1] = 44100 / 2;

  LazyEngine engine(sample.s, 0);
  // Note 1 selects slice 1 (pitch index = slice index)
  chipnomadQueuePlaybackPreviewNote(engine.state, 0,
                                    engine.state->project.pitchTable.octaveSize * 4 + 1, 0);
  engine.render(882);

  SampleVoice* voice = engine.state->sampleVoices[0][0];
  REQUIRE(voice->active());
  // EQUAL playback starts at the bound (frame 22050), not the loop start.
  // The first tick renders 882 frames at step 1.0, so the cursor has
  // already advanced past the bound when we read it.
  const double pos = voice->playbackFrame();
  CHECK(pos >= 22050.0);
  CHECK(pos < 24000.0);
}

TEST_CASE("stop preview resets the phrase row and the voice") {
  EngineSample sample;
  sample.init(44100);
  sample.s.slice = sampleEncodeSlice(sliceModeLazy, 1);

  LazyEngine engine(sample.s, 0);
  engine.startPreview(0);
  engine.render(882);
  SampleVoice* voice = engine.state->sampleVoices[0][0];
  REQUIRE(voice->active());

  chipnomadQueuePlaybackStopPreview(engine.state, 0);
  engine.render(882);

  const PlaybackStatus* status = chipnomadGetPlaybackStatus(engine.state);
  CHECK(status->tracks[0].mode != PlaybackMode::phraseRow);
  // The voice is killed on the next update pass
  CHECK_FALSE(voice->active());
}

TEST_CASE("playbackFrame advances during playback") {
  EngineSample sample;
  sample.init(44100);
  sample.s.slice = sampleEncodeSlice(sliceModeLazy, 1);

  LazyEngine engine(sample.s, 0);
  engine.startPreview(0);
  engine.render(882);
  SampleVoice* voice = engine.state->sampleVoices[0][0];
  REQUIRE(voice->active());
  const double early = voice->playbackFrame();
  CHECK(early < 2000.0);

  // Render ~0.25 s more; the cursor must have moved forward
  engine.render(11025);
  const double later = voice->playbackFrame();
  CHECK(later > early);
  CHECK(later > 10000.0);
}

TEST_CASE("granular path reports an advancing playbackFrame") {
  // speedPercent != 100 with speedAlgorithm 0 -> granular path, where the
  // plain position_ cursor is NOT advanced. playbackFrame() must still
  // report the interpolated grain cursor.
  EngineSample sample;
  sample.init(44100);
  sample.s.slice = sampleEncodeSlice(sliceModeLazy, 1);
  sample.s.speedPercent = 200; // double speed

  LazyEngine engine(sample.s, 0);
  engine.startPreview(0);
  engine.render(882);
  SampleVoice* voice = engine.state->sampleVoices[0][0];
  REQUIRE(voice->active());
  const double early = voice->playbackFrame();
  CHECK(early < 4000.0);

  engine.render(11025);
  const double later = voice->playbackFrame();
  CHECK(later > early);
  // Double speed: ~0.5 s of source consumed in 0.25 s
  CHECK(later > 20000.0);
}

TEST_CASE("LAZY preview survives the PLAY release (app-level guard)") {
  // This exercises the app.cpp guard indirectly: the preview must still be
  // running after the "key release" event (keys == 0) that would normally
  // auto-stop a phrase row. The guard itself is UI code; here we verify the
  // engine contract it relies on: a phrase row keeps playing until an
  // explicit stop command arrives.
  EngineSample sample;
  sample.init(44100);
  sample.s.slice = sampleEncodeSlice(sliceModeLazy, 1);

  LazyEngine engine(sample.s, 0);
  engine.startPreview(0);
  engine.render(882);
  CHECK(chipnomadGetPlaybackStatus(engine.state)->tracks[0].mode == PlaybackMode::phraseRow);

  // Simulate several UI ticks with no keys held (the PLAY release moment)
  for (int i = 0; i < 10; ++i) engine.render(882);
  CHECK(chipnomadGetPlaybackStatus(engine.state)->tracks[0].mode == PlaybackMode::phraseRow);
  CHECK(engine.state->sampleVoices[0][0]->active());
}

// --- Manual checklist (UI-only, screen_sample_settings.cpp) ---------------
//
// The following behaviors live in the screen layer and cannot be exercised
// in the test build (screen_sample_settings.cpp is not linked into tests):
//
// 1. Slice row, Mode cell: cycle to LAZY -> single whole-loop slice; with
//    existing EQUAL/AUTO chops they are stashed (no dialog), and cycling
//    back to EQUAL/AUTO restores them verbatim.
// 2. Tap PLAY on the sample screen in LAZY mode: full-sample playback
//    starts and KEEPS RUNNING after the key is released (app.cpp guard:
//    sampleLazyPlaybackActive suppresses the phrase-row auto-stop).
// 3. While the LAZY playback runs, a vertical marker line tracks the
//    playback position across the waveform preview (textValue color).
// 4. Every EDIT click during the playback drops a slice at the marker;
//    the Number cell count grows, the new slice becomes current.
// 5. EDIT clicks within 50 ms of an existing bound (or the loop start)
//    show "Too close to slice" and change nothing.
// 6. EDIT clicks while NOT playing show "Not playing".
// 7. Tap PLAY again: playback stops, the marker disappears, the Frame cell
//    un-dims.
// 8. The Frame cell dims while the playback-drop is armed (drawField dim
//    condition includes sampleLazyPlaybackActive for col 2).
// 9. Leaving the screen stops the preview and resets the flag (setup()
//    clears sampleLazyPlaybackActive).
// 10. PLAY while the song is playing falls through and stops the song
//     (no preview starts).
// 11. Slice markers drawn during LAZY playback reflect the dropped bounds
//     immediately (settingsRepaintSlice after each drop).
// 12. SHIFT + PLAY in LAZY starts phrase playback like on every other
//     screen (the PLAY intercept is an exact key match, so SHIFT+PLAY
//     falls through to the app-level handler).
// 13. EDIT tap on the Number or Frame cell previews the current slice in
//     every slice mode; releasing the key stops it (app.cpp auto-stop),
//     and the preview does not arm the LAZY playback-drop.

}  // TEST_SUITE("lazy_mode")

TEST_CASE("Timing round trips without using an FX lane") {
  auto* state=chipnomadCreate();
  auto& p=state->project;
  projectInitAY(&p);
  auto& rows=p.phrases[0].rows;
  for (int i=0;i<3;i++) {
    rows[i].note=48;
    rows[i].timing=(i-1)*5;
    rows[i].fx[2]={fxPAN,130};
  }
  REQUIRE(projectSave(&p,"tests/test_timing.cnm")==0);
  projectInitAY(&p);
  REQUIRE(projectLoad(&p,"tests/test_timing.cnm")==0);
  for (int i=0;i<3;i++) {
    CHECK(rows[i].timing==(i-1)*5);
    CHECK(rows[i].fx[2].command==fxPAN);
  }
  chipnomadDestroy(state);
  std::remove("tests/test_timing.cnm");
}
