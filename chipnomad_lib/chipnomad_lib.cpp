#include "audio_monitor.h"
#include "send_gain.h"
#include "chipnomad_lib.h"
#include "clap_host.h"
#include <type_traits>
#include "soundbank_fx.h"
#include "chipnomad_lib_live_stick.h"
#include "playback.h"
#include "playback_internal.h"
#include "synth/braids_voice.h"
#include "synth/sample_voice.h"
#include "synth/sample_age.h"
#include "phrase_evolve.h"
#include "phrase_print.h"
#include "phrase_memory.h"
#include "interaction.h"
#include "synth/soundbank_voice.h"
#include "synth/scwf_voice.h"
#undef LUT_FM_FREQUENCY_QUANTIZER
#undef LUT_FM_FREQUENCY_QUANTIZER_SIZE
#include "synth/plaits_voice.h"
#include "synth/plaits_alt_voice.h"
#include "synth/achchid_voice.h"
#include "synth/drum_synth_voice.h"
#include "synth/mme_voice.h"
#include "synth/monk_voice.h"
#include "synth/audio_input_voice.h"
#include "synth/track_audio_modulation.h"
#include "monk_patch.h"
#include "synth/sintered_voice.h"
#include "synth/bass808_voice.h"
#include "synth/opll_voice.h"
#include "synth/sid_voice.h"
#include "synth/dx7_voice.h"
#include "dx7_patch.h"
#include "opll_presets.h"
#include "opl_patch.h"
#include "simple_chip_presets.h"
#include "synth/simple_chip_voice.h"
#include "synth/opl_voice.h"
#include "synth/four_op_voice.h"
#include "synth/master_effects.h"
#include "midi/midi_router.h"
#include "midi/midi_recording.h"
#include "link/link_client.h"
#include "track_bounce.h"
#include <math.h>
#include <algorithm>
#include <initializer_list>
#include <atomic>
#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include <new>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <thread>
#include <vector>

#ifndef CCT_FLFO_MAX_CONTROL_FRAMES
#define CCT_FLFO_MAX_CONTROL_FRAMES 8
#endif

#ifdef CCT_EFFECT_REFERENCE_PATH
static constexpr bool kOptimizeEffectBuses = false;
#else
static constexpr bool kOptimizeEffectBuses = true;
#endif

static void detectAYPitchConflicts(ChipNomadState* state);
static void updateBraidsVoices(ChipNomadState* state);
static void updateSampleVoices(ChipNomadState* state, int scheduledOwner=-1, bool transportTick=false);
static void updateAudioInputVoices(ChipNomadState* state);
static void updateSoundbankVoices(ChipNomadState* state);
static void updateSCWFVoices(ChipNomadState* state);
static void updatePlaitsVoices(ChipNomadState* state);
static void updatePlaitsAltVoices(ChipNomadState* state);
static void updateAChChidVoices(ChipNomadState* state);
static void updateDrumSynthVoices(ChipNomadState* state);
static void updateMMEVoices(ChipNomadState* state);
static void updateMonkVoices(ChipNomadState* state);
static void updateSinteredVoices(ChipNomadState* state);
static void updateBass808Voices(ChipNomadState* state);
static void updateOPLLVoices(ChipNomadState* state);
static void updateDX7Voices(ChipNomadState* state);
static void updateFourOpVoices(ChipNomadState* state);
static void updateOPLVoices(ChipNomadState* state);
static void updateSimpleChipVoices(ChipNomadState* state);
static void updateSIDVoices(ChipNomadState* state);
static void applyVoiceEvents(ChipNomadState* state, uint64_t dueMicros);
static int audioRateModulationFrames(const ChipNomadState* state);
static void updateAudioRateModulations(ChipNomadState* state, int frames);
static void motionRecordFrame(ChipNomadState* state);
static int instrumentFXCutoff(uint8_t value);
static int slewEngineFX(PlaybackTrackState*, FX, int);
static void updateInsertValues(ChipNomadState*);
static int effectivePan(ChipNomadState*, int, bool);

struct ClapRuntime {
  static constexpr uint32_t eventCapacity = 128;
  struct ParameterRange { uint32_t id; double minimum, maximum; };
  std::unique_ptr<chipnomad::clap_host::Plugin> plugin;
  std::string pluginId, path;
  uint32_t stateHandle = 0;
  uint32_t stateSize = 0;
  double sampleRate = 0;
  uint32_t maxFrames = 0;
  bool instrument = false;
  std::vector<ParameterRange> parameterRanges;
  std::vector<float> inputLeft, inputRight, outputLeft, outputRight;
  std::array<chipnomad::clap_host::Event, eventCapacity> pendingEvents{};
  uint32_t pendingCount = 0;
  uint8_t activeNotes[128]{};
  std::atomic<bool> processing{false};
  std::atomic<bool> failed{false};
  std::atomic<bool> reported{false};

  bool queueEvent(const chipnomad::clap_host::Event& event) {
    if (pendingCount >= pendingEvents.size()) {
      failed.store(true, std::memory_order_relaxed);
      return false;
    }
    pendingEvents[pendingCount++] = event;
    return true;
  }
};

// Single producer and single consumer. Each owns one slot and exchanges
// it with the middle slot. Old unread frames can be dropped, never blocked on.
template<typename T> class LatestFrame {
  T frames[3];
  static constexpr int ready=4;
  std::atomic<int> middle{1};
  int producer=0,consumer=2;
public:
  T& write() { return frames[producer]; }
  void send() { producer=middle.exchange(producer|ready,std::memory_order_acq_rel)&3; }
  const T* read() {
    if (!(middle.load(std::memory_order_acquire)&ready)) return nullptr;
    consumer=middle.exchange(consumer,std::memory_order_acq_rel)&3;
    return &frames[consumer];
  }
};

// Only active rows belong to the playback snapshot. Clear previously active
// tails on shrink. No allocation, locks or lifetime management on the mixer.
static void publishRows(Project& to,const Project& from) {
  auto* dst=reinterpret_cast<unsigned char*>(&to);
  const size_t first=reinterpret_cast<unsigned char*>(&to.phrases)-dst;
  const size_t end=first+sizeof(to.phrases);
  auto* src=reinterpret_cast<const unsigned char*>(&from);
  memcpy(dst,src,first);
  memcpy(dst+end,src+end,sizeof(Project)-end);
  for (int id=0;id<PROJECT_MAX_PHRASES;++id) {
    auto& target=to.phrases[id];
    const auto& phrase=from.phrases[id];
    const int old=target.steps(), n=phrase.steps();
    memcpy(&target,&phrase,offsetof(Phrase,rows)+n*sizeof(PhraseRow));
    // A freshly recycled slot may never have held the removed rows.
    // Zero memory is a note at pitch zero, not an empty tracker cell.
    if (old>n) {
      PhraseRow blank{};
      blank.note=blank.instrument=EMPTY_VALUE_8;
      blank.volume=EMPTY_VALUE_16;
      for (auto& fx:blank.fx) fx={FX_ID_EMPTY,0};
      std::fill(target.rows+n,target.rows+old,blank);
    }
  }
}

static int soundingPhrase(Project& p,const PlaybackTrackState& track,int t) {
  if (track.liveSong<0 || track.liveSong>=PROJECT_MAX_LENGTH || track.liveChain<0 ||
      track.liveChain>=16 || track.liveStep<0 || track.liveStep>=PHRASE_STEPS || t>=p.tracksCount)
    return -1;
  int id=playbackResolvePhraseAt(&p,track.liveSong,t,track.liveChain);
  return id<PROJECT_MAX_PHRASES && track.liveStep<p.phrases[id].steps() ? id:-1;
}

static float effectiveTrackSend(ChipNomadState*, int, bool);
static bool interactionHit(Project&,const PlaybackTrackState&,int);

// A live drag changes only the feed into the effect. Do not reset the effect
// buffer or smooth sequenced hits, which must keep their original attack.
struct LiveSendRamp {
  float current = 0;
  int remaining = 0;
  void begin(float previous, int sampleRate) {
    if (!remaining) current = previous;
    remaining = std::max(1, sampleRate / 200);
  }
  float next(float target) {
    if (!remaining) return target;
    current += (target - current) / remaining;
    return --remaining ? current : target;
  }
};

// One active transport clock per (track, phrase). The clock is independent
// of chord size, Cycle phase, lookahead and the number of source ticks
// consumed by wide Drift. Reading it never advances a second time.
class EvolveMemory {
  EvolveGroup groups[PROJECT_MAX_TRACKS]{};
  // Separate from the outgoing voice, which may end before a Drift hit is due.
  struct PendingStart {
    SampleStart start;
    int pitchCents;
    uint32_t rate;
    int phrase;
    SampleCut cut;
    int row;
    bool report;
    int onsetInstrument;
    uint32_t beatStamp;
    StartPattern pattern;
  };
  struct PreviousOnset { int instrument; uint32_t first; };
  PreviousOnset lastOnset[PROJECT_MAX_TRACKS]{};
  PendingStart pendingStart[PROJECT_MAX_TRACKS]{};
  uint32_t elapsed[PROJECT_MAX_TRACKS][PROJECT_MAX_PHRASES]{};
  // The single Phrase editor can audition several Freeze/Unfreeze pairs.
  // Keep the unedited timeline until the editor explicitly commits.
  int draftFreeze=-1;
  uint32_t originalTime[PROJECT_MAX_TRACKS]{};
 public:
  PhraseMemory memory;
  PhrasePrint print;
  // Only the producer scans the phrase. The render thread receives the plan
  // with the exact snapshot it describes, including a one-phrase preview.
  evolveFill::Plan fills[PROJECT_MAX_PHRASES]{};
  evolveFill::ScalePlan scales[PROJECT_MAX_TRACKS]{};
  static void planFills(Project& p,evolveFill::Plan* bank) {
    for (int i=0;i<PROJECT_MAX_PHRASES;++i) {
      auto& ph=p.phrases[i];
      if (ph.evolve.filling()) bank[i].prepareFor(p,ph,ph.evolve);
    }
  }
  uint16_t pendingMemory[PROJECT_MAX_TRACKS]{};
  EvolveReading active[PROJECT_MAX_TRACKS]{};
  // A local preview affects every track sharing that phrase. Full commits
  // and a project key change must rebuild all pitch plans.
  void invalidateGroups(int phrase=-1) {
    for (auto& group:groups) if (phrase<0 || group.phrase==phrase) group.phrase=-1;
    for (auto& scale:scales) if (phrase<0 || scale.phrase==phrase) scale.phrase=-1;
    for (auto& start:pendingStart) start={};
  }
  void begin() {
    invalidateGroups();
    for (auto& id:pendingMemory) id=0;
    memory.begin();
    for (auto& last:lastOnset) last={-1,0};
    memset(elapsed,0,sizeof(elapsed));
    memset(originalTime,0,sizeof(originalTime));
    memset(active,0,sizeof(active));
  }
  void change(int id,const EvolveSettings& old,const EvolveSettings& next,bool preview,bool apply=false) {
    if (preview && next.frozen && !old.frozen && draftFreeze!=id) {
      draftFreeze=id;
      for (int t=0;t<PROJECT_MAX_TRACKS;++t) originalTime[t]=elapsed[t][id];
    }
    if (old.enabled() && !next.enabled()) {
      for (auto& bank:elapsed) bank[id]=0;
    } else if (!preview && !apply && draftFreeze==id) {
      for (int t=0;t<PROJECT_MAX_TRACKS;++t) elapsed[t][id]=originalTime[t];
    } else if (old.frozen && !next.frozen) {
      for (auto& bank:elapsed) bank[id]=old.frozenTick;
    }
    if (!preview && draftFreeze==id) draftFreeze=-1;
  }
  void reconcile(const Project& old,const Project& next,int audition,int applied) {
    invalidateGroups();
    for (int i=0;i<PROJECT_MAX_PHRASES;++i)
      change(i,old.phrases[i].evolve,next.phrases[i].evolve,i==audition,i==applied);
  }
  void tick(Project& p,const PlaybackState& playback) {
    for (int t=0;t<p.tracksCount;++t) {
      auto& display=active[t];
      if (display.phrasePlusOne && p.phrases[display.phrasePlusOne-1].evolve.enabled()) {
        ++elapsed[t][display.phrasePlusOne-1];
        if (display.phrasePlusOne-1==draftFreeze) ++originalTime[t];
      }
      const auto previous=display;
      display={};
      const auto& track=playback.tracks[t];
      if (track.mode==PlaybackMode::none || track.mode==PlaybackMode::stopped ||
          track.mode==PlaybackMode::phraseRow) continue;
      const auto id=playbackResolvePhraseAt(&p,track.songRow,t,track.chainRow);
      if (id>=PROJECT_MAX_PHRASES) continue;
      const auto& e=p.phrases[id].evolve;
      if (!e.enabled()) continue;
      display.phrasePlusOne=id+1;
      if (e.range.active() && !e.bypass) {
        display.pattern=e.range;
        display.beatStamp=sampleMotion::readingStamp(e,p.tickRate);
        if (previous.phrasePlusOne==display.phrasePlusOne && previous.pattern==e.range &&
            previous.beatStamp==display.beatStamp) {
          memcpy(display.cuts,previous.cuts,sizeof(display.cuts));
          display.cutRevision=previous.cutRevision;
        }
      }
      if (e.startMs && !e.bypass && previous.phrasePlusOne==display.phrasePlusOne)
        display.lastStartPlusOne=previous.lastStartPlusOne;
      display.ticks=e.timeAt(elapsed[t][id]);
      const float value=evolveProgress(e,display.ticks,display.returning);
      display.percent=uint8_t(value*100.f+.5f);
    }
  }
  uint32_t atAttack(int t,int id,int lookahead) const {
    // tick() runs after playbackNextFrame. A newly entered phrase resumes
    // its stored time, whereas the old phrase owns the just elapsed tick.
    return elapsed[t][id]+(active[t].phrasePlusOne==id+1 ? 1+lookahead:0);
  }
  float timingMs(Project& p,int t,int id,int row,int lookahead) {
    const auto& ph=p.phrases[id];
    if (!ph.evolve.timing || ph.evolve.bypass || !ph.evolve.selected(row))
      return noteTimingMs(ph.rows[row],0,p.tickRate);
    auto& group=groups[t];
    if (group.phrase!=id) group.prepare(p,id);
    const auto tick=ph.evolve.timingMode ? atAttack(t,id,0)+lookahead:atAttack(t,id,lookahead);
    return combinedTimingMs(ph.rows[row],ph.evolve,evolveTimingMs(ph.evolve,group,row,tick,p.tickRate),p.tickRate);
  }
  bool rest(Project& p,int t,int id,int row,int lookahead) {
    auto& group=groups[t];
    if (group.phrase!=id) group.prepare(p,id);
    return group.rests(p.phrases[id].evolve,row,atAttack(t,id,lookahead));
  }
  void cancelStart(int t) {
    if (t<PROJECT_MAX_TRACKS) { pendingStart[t]={}; pendingMemory[t]=0; }
  }
  int ageSlice(int t,const InstrumentSample& s,int fallback) const {
    if (t>=PROJECT_MAX_TRACKS || !pendingStart[t].cut.valid()) return fallback;
    return int(sampleMotion::sliceAt(s,pendingStart[t].cut.first));
  }
  void trigger(SampleVoice& voice,int t,ChipNomadState& state) {
    // All gain contributors have staged their values. Commit at noteOn,
    // including Drift's split callback. A cancelled launch spends nothing.
    float memoryGain=1.f;
    if (t<PROJECT_MAX_TRACKS && pendingMemory[t]) {
      const auto& track=state.playbackState.tracks[t];
      const int id=pendingMemory[t]-1;
      pendingMemory[t]=0;
      const auto& ph=state.audioProject.phrases[id];
      if (soundingPhrase(state.audioProject,track,t)==id && memory.listens(id,ph.evolve,track.liveStep)) {
        memoryGain=memory.trigger(t,id,ph,track.liveStep,track.livePosition,track.liveGrid);
        voice.scalePendingAttack(memoryGain);
      }
    }
    if (t>=PROJECT_MAX_TRACKS) { voice.noteOn(); return; }
    const auto request=pendingStart[t];
    const auto frames=request.rate ? voice.noteOn(request.start,request.pitchCents,request.cut):voice.noteOn();
    const auto& live=state.playbackState.tracks[t];
    if (print.accepts(t,live.liveGrid) && live.liveStep>=0 && live.liveStep<PHRASE_STEPS) {
      const auto id=soundingPhrase(state.audioProject,live,t);
      if (id>=0) {
        const auto& row=live.liveFill ? live.filledRow:state.audioProject.phrases[id].rows[live.liveStep];
        print.hit(t,live.liveGrid,row,memoryGain,
                  request.rate ? request.pitchCents:row.dynamics.pitchCents,request.cut,
                  request.rate ? SampleStart::micros(frames,request.rate):0);
      }
    }
    if (!request.rate) return;
    cancelStart(t);
    if (request.report && active[t].phrasePlusOne==request.phrase+1 && request.cut.valid() &&
        request.beatStamp==active[t].beatStamp && request.pattern==active[t].pattern &&
        voice.active() && voice.playbackFrame()==request.cut.first) {
      lastOnset[t]={request.onsetInstrument,request.cut.first};
      active[t].cuts[request.row]=request.cut;
      ++active[t].cutRevision;
    }
    if (request.start.amountMs && active[t].phrasePlusOne==request.phrase+1)
      active[t].lastStartPlusOne=uint16_t(1+(uint64_t(frames)*10000+request.rate/2)/request.rate);
  }
  evolveFill::ScalePlan& scaleFor(Project& p,const PlaybackState& playback,int t,int id,int shift) {
    const auto context=evolveFill::ScaleContext::at(p,t,shift,playback.scaleRoot,playback.scalePreset);
    auto& scale=scales[t];
    if (scale.phrase!=id || !(scale.context==context))
      scale.build(p,id,p.phrases[id].evolve,fills[id],context,p.grooveSettings.pitchKey);
    return scale;
  }
  const EvolveAccent* accentFor(Project& p,const PlaybackState& playback,int t,int id) {
    const auto& e=p.phrases[id].evolve;
    if (!e.accent() || !e.filling()) return nullptr;
    if (!e.fill.scaleRange) return &fills[id].accent;
    const auto& track=playback.tracks[t];
    const int shift=track.mode==PlaybackMode::phraseRow ? 0:
      int8_t(playbackResolveTransposeAt(&p,track.liveSong,t,track.liveChain));
    return &scaleFor(p,playback,t,id,shift).accent;
  }
  // Same trim and Evolve gain as attack() for an eligible Interaction
  // source. Called before tick(), without staging Start/Pitch twice.
  float sourceGain(Project& p,const PlaybackState& playback,int t,int id,int row) {
    const auto& ph=p.phrases[id];
    const auto& e=ph.evolve;
    const auto trim=ph.rows[row].sourceTrim();
    if (!e.velocity || e.bypass || !e.selected(row)) return trim;
    auto& group=groups[t];
    if (group.phrase!=id) group.prepare(p,id);
    return trim*evolveMultiplier(e,group,row,atAttack(t,id,0),accentFor(p,playback,t,id));
  }
  struct AttackGain { float voice=1.f, source=1.f; };
  AttackGain attack(Project& p,int t,const PlaybackTrackState& track,const PlaybackState& playback,unsigned original) {
    const int id=soundingPhrase(p,track,t);
    if (id<0) return {};
    const auto& ph=p.phrases[id];
    const auto& e=ph.evolve;
    if (track.liveFill && !track.filledRow.dynamics.pitchCents)
      return {track.filledRow.trim(),track.filledRow.sourceTrim()};
    // Scale is an already resolved pitch. Route it like a printed row
    // after slice selection, without staging any live motion a second time.
    const auto& row=track.liveFill ? track.filledRow:ph.rows[track.liveStep];
    if (row.instrument!=track.note.instrument) return {};
    if (!track.liveFill && memory.listens(id,e,track.liveStep) && track.livePosition>=0 &&
        track.livePosition<ph.steps() && interactionHit(p,track,t))
      pendingMemory[t]=uint16_t(id+1);
    const AttackGain trim{row.trim(),row.sourceTrim()};
    const bool live=!track.liveFill && (e.velocity || e.starts() || e.pitchCents) && !e.bypass && e.selected(track.liveStep);
    const bool fixed=(row.dynamics.startMicros || row.dynamics.cut.valid()) && evolveStartEligible(p,row);
    const bool pitched=row.dynamics.pitchCents && evolvePitchEligible(p,row);
    if (!live && !fixed && !pitched) return trim;
    auto& group=groups[t];
    if (live && group.phrase!=id) group.prepare(p,id);
    for (auto table:{track.note.instrumentTable.tableIdx,track.note.auxTable.tableIdx})
      if (table!=EMPTY_VALUE_8 && !tableIsEmpty(&p,table)) return trim;
    const bool moving=live && e.starts() && group.startPosition[track.liveStep];
    const bool tune=live && e.pitchCents && group.pitchPosition[track.liveStep];
    if ((fixed || moving || pitched || tune) &&
        track.chordVoiceCount==1 && !track.note.layerGainActive && !track.midiPending &&
        track.mode!=PlaybackMode::none && track.note.volume) {
      // A clean row can still inherit active FX from an earlier event.
      bool clean=true;
      for (int i=0;i<fxTotalCount;++i) if (track.note.fx[i].isOn && i!=fxSLI && i!=fxSPT) {
        clean=false;
        break;
      }
      const auto& sli=track.note.fx[fxSLI];
      if (sli.isOn && sli.fxValue) {
        bool explicitSlice=false;
        for (auto cell:row.fx) if (cell.command==fxSLI && cell.value==sli.fxValue) explicitSlice=true;
        if (!explicitSlice) clean=false;
      }
      if (clean) {
        SampleStart start{};
        SampleCut cut{};
        const auto& sample=p.instruments[row.instrument].chip.sample;
        if (!track.note.fx[fxSPT].isOn) {
          if ((moving && e.range.active()) || (fixed && row.dynamics.cut.valid())) {
            cut=sampleMotion::resolve(sample,row,original,e,
                moving?group.startPosition[track.liveStep]:0,group.startCount,
                track.liveStep,elapsed[t][id],track.liveGrid,p.tickRate,nullptr,
                &p.onsets[row.instrument],
                lastOnset[t].instrument==row.instrument?lastOnset[t].first:UINT32_MAX);
          }
          if (moving) start=evolveSampleStart(e,group,track.liveStep,elapsed[t][id]);
          if (fixed) start.baseMicros=row.dynamics.startMicros;
        }
        if (tune && e.pitchMode) {
          const int transpose=int8_t(playbackResolveTransposeAt(&p,track.liveSong,t,track.liveChain));
          const bool quantize=p.scaleApply && !p.scaleMode && (p.scaleTracksMask&(1u<<t)) &&
                              p.pitchTable.octaveSize==12;
          const int root=quantize ? playback.scaleRoot:0;
          const uint16_t mask=quantize ? (playback.scalePreset==scaleCustom ?
            p.scaleCustomMask:scalePresetMask(playback.scalePreset)):0;
          auto& plan=group.pitch;
          if (plan.transpose!=transpose || plan.quantRoot!=root || plan.quantMask!=mask)
            plan.build(p,id,e,group.pitchPosition,transpose,p.grooveSettings.pitchKey,root,mask);
        }
        const int movement=tune ? evolvePitch(e,group,track.liveStep,elapsed[t][id]):0;
        const int cents=combinedPitch(pitched ? row.dynamics.pitchCents:0,movement);
        if (cut.valid()) start={};
        // A temporary Free preview while analysis runs must never become
        // a frozen transient hit when the completed bank arrives.
        const bool report=moving && e.range.active() &&
            (!e.range.transient || e.frozen || p.onsets[row.instrument].source==sampleMotion::onsetSource(sample));
        pendingStart[t]={start,cents,sample.sampleRate,id,cut,track.liveStep,
                         report,(e.range.transient || e.range.grid)?int(row.instrument):-1,sampleMotion::readingStamp(e,p.tickRate),e.range};
      }
    }
    if (!live) return trim;
    const float velocity=evolveMultiplier(e,group,track.liveStep,elapsed[t][id],accentFor(p,playback,t,id));
    return {trim.voice*velocity,trim.source*velocity};
  }
};

class AudioCommandQueue {
  using VocoderPool = TrackAudioVocoderPool<VOICE_OWNER_COUNT * 4>;
 public:
  MidiRecording midiRecording;
  SampleAgeMemory sampleAge;
  EvolveMemory evolve;
  InteractionEngine interaction;
  struct SendRamps { LiveSendRamp reverb, delay; };
  SendRamps sends[PROJECT_MAX_TRACKS]{};

  void changeSend(ChipNomadState* state, int t, FXId id, int value) {
    auto& fx = state->playbackState.tracks[t].note.fx[id];
    if (value < 0 ? !fx.isOn : fx.isOn && fx.fxValue == value) return;
    auto& ramp = id == fxRSN ? sends[t].reverb : sends[t].delay;
    ramp.begin(effectiveTrackSend(state, t, id == fxRSN), state->sampleRate);
    fx.isOn = value >= 0;
    if (fx.isOn) fx.fxValue = uint8_t(value);
  }
  // Same path for queued gestures, preview, Clear, replacement and Undo.
  // Leave sequenced changes and the filter's original gain curve untouched.
  bool changeSampleFX(ChipNomadState* state, int t, FXId id, int value) {
    auto& note = state->playbackState.tracks[t].note;
    if (note.instrument >= PROJECT_MAX_INSTRUMENTS ||
        state->audioProject.instruments[note.instrument].type != InstrumentType::Sample)
      return false;
    auto& fx = note.fx[id];
    if (value < 0 ? !fx.isOn || fx.tableSource : fx.isOn && fx.fxValue == value) return true;
    for (auto* voice : state->sampleVoices[t])
      if (voice) voice->bridgeLiveEdit(state->audioProject.tickRate);
    if (value < 0) fx.isOn = 0;
    else {
      FXCell cell{id, uint8_t(value)};
      initFX(&state->playbackState, t, &cell, nullptr, -1);
    }
    return true;
  }
  LatestFrame<EQPreview> eqEdits;
  struct Reference { int track=-1,id=0,transpose=0; bool phrase=false; };
  LatestFrame<Reference> auditions;
  Reference listening;
  uint16_t oldCell;
  ChainRow oldRow;
  PatternBar oldBar;
  uint8_t oldLength;
  PlayheadMode oldHead;

  // Audio-thread only. Overlay one path for the duration of a sequencer
  // tick. Neither the published snapshot nor the editor's Project is edited.
  void beginAuditionTick(ChipNomadState* state) {
    auto& p=state->audioProject;
    auto& playback=state->playbackState;
    const auto* request=auditions.read();
    if (request) {
      cancelPendingStart();
      chipnomadMidiPanic(state);
      playbackStop(&playback);
      listening=*request;
    }
    int t=listening.track;
    if (t<0) return;
    if (t>=p.tracksCount) { listening={}; return; }
    oldCell=p.song[0][t];
    oldHead=p.playheadMode;
    p.playheadMode=PlayheadMode::followPattern;
    p.song[0][t]=listening.phrase ? 0:listening.id;
    if (listening.phrase) {
      // A one-bar context gives a standalone phrase the destination transpose.
      oldRow=p.chains[0].rows[0];
      oldBar=p.patterns[0].bars[0];
      oldLength=p.patterns[0].length;
      p.chains[0].rows[0]={uint16_t(listening.id),uint8_t(listening.transpose)};
      p.patterns[0].bars[0]={uint16_t(listening.id),uint8_t(listening.transpose)};
      p.patterns[0].length=1;
    }
    if (!request) return;
    if (listening.phrase) playbackStartPhrase(&playback,t,0,0,0);
    else playbackStartChain(&playback,t,0,0,0);
  }
  void endAuditionTick(ChipNomadState* state) {
    int t=listening.track;
    if (t<0) return;
    auto& p=state->audioProject;
    p.song[0][t]=oldCell;
    p.playheadMode=oldHead;
    if (listening.phrase) {
      p.chains[0].rows[0]=oldRow;
      p.patterns[0].bars[0]=oldBar;
      p.patterns[0].length=oldLength;
    }
    if (state->playbackState.tracks[t].mode==PlaybackMode::stopped) listening={};
  }
  EQPreview edit;
  struct AudioWindow { float samples[kSpectrumFrames*2]; };
  LatestFrame<AudioWindow> spectrum;
  int written=0;

  void applyEQ() {
    if (const auto* next=eqEdits.read()) {
      if (next->scope==EQPreview::closed || edit.scope==EQPreview::closed) written=0;
      edit=*next;
    }
  }
  void collectSpectrum(const float* stereo,int count) {
    if (edit.scope==EQPreview::closed) return;
    while (count>0) {
      int n=std::min(count,kSpectrumFrames-written);
      memcpy(spectrum.write().samples+2*written,stereo,n*2*sizeof(float));
      if ((written+=n)==kSpectrumFrames) { spectrum.send(); written=0; }
      count-=n;
      stereo+=2*n;
    }
  }
  const InstrumentEQ* instrumentFilter(const Project& p,int id,bool& editing) const {
    editing=edit.scope==EQPreview::instrument && edit.target==id;
    if (id<0 || id>=PROJECT_MAX_INSTRUMENTS) return nullptr;
    if (editing) return edit.bypass ? nullptr:&edit.eq;
    const auto& inst=p.instruments[id];
    return inst.eqBypass || inst.eq>=PROJECT_EQ_BANKS ? nullptr:&p.eqBanks[inst.eq];
  }
  int pushMidiInput(int track, uint8_t note, uint8_t instrument, uint8_t velocity,
                    uint64_t timestamp, int record, MidiRecordMode mode) {
    int flags = velocity | (record ? (mode == MidiRecordMode::free ? 0x200 : 0x100) : 0);
    const unsigned head = midiHead_.load(std::memory_order_relaxed);
    const unsigned next = (head + 1) % kCommandCapacity;
    if (next != midiTail_.load(std::memory_order_acquire)) {
      midiInputs_[head] = {track, note, instrument, flags, timestamp};
      midiHead_.store(next, std::memory_order_release);
      return 1;
    }
    commandOverflow_.fetch_add(1, std::memory_order_relaxed);
    midiReleaseMask_.fetch_or(1u << track, std::memory_order_release);
    return 0;
  }
  bool applyMidiCommands(ChipNomadState* state) {
    unsigned tail = midiTail_.load(std::memory_order_relaxed);
    const unsigned head = midiHead_.load(std::memory_order_acquire);
    bool changed = tail != head;
    while (tail != head) {
      const auto& command = midiInputs_[tail];
      playbackMidiInput(&state->playbackState, command.a, (uint8_t)command.b,
                        (uint8_t)command.c, command.d & 0x7f);
      midiRecords_[midiRecordCount_++] = command;
      tail = (tail + 1) % kCommandCapacity;
    }
    midiTail_.store(tail, std::memory_order_release);
    const unsigned release = midiReleaseMask_.exchange(0, std::memory_order_acq_rel);
    for (int t = 0; t < state->audioProject.tracksCount; ++t)
      if (release & (1u << t)) {
        playbackMidiInput(&state->playbackState, t, 0, 0, 0);
        midiRecording.cancel(t);
      }
    return changed || release != 0;
  }
  void recordMidiTick(const PlaybackState& playback, uint64_t dueMicros) {
    midiRecording.observe(playback, dueMicros, chipnomadMotionMode() == 1);
    recordPendingMidi();
  }
  void recordPendingMidi() {
    for (unsigned i = 0; i < midiRecordCount_; ++i) {
      const auto& command = midiRecords_[i];
      if (command.d & 0x300)
        midiRecording.record(command.a, (command.d & 0x7f) ? (uint8_t)command.b : NOTE_OFF, (uint8_t)command.c,
          command.d & 0x7f, command.timestamp,
          command.d & 0x200 ? MidiRecordMode::free : MidiRecordMode::quantized);
      else midiRecording.finish(command.a, command.timestamp);
    }
    midiRecordCount_ = 0;
  }
  bool hasSoundbank(uint32_t handle) const {
    for (const auto& slot : projectSlots_)
      if (slot.state.load() != kFree)
        for (const auto& i : slot.value.project.instruments)
          if (i.type == InstrumentType::SoundFont && i.chip.soundfont.prepared == handle)
            return true;
    return false;
  }
  struct PendingStart { PlaybackMode mode; int trackIdx; int songRow; int chainRow; int loop; uint64_t waitUntilMicros; };
  void discardPublishedStart() {
    const int old = pendingStartPublished_.exchange(-1, std::memory_order_acq_rel);
    if (old >= 0) releasePublished(pendingStartSlots_, old);
  }
  void requestStop() {
    // Drop the unclaimed request here. The audio thread clears its own held
    // copy on Stop and can still accept a new start queued after this call.
    discardPublishedStart();
    stopRequested_.store(1, std::memory_order_release);
  }

  int takeStopRequest() { return stopRequested_.exchange(0, std::memory_order_acq_rel); }

  int pushProject(const Project& project, int sampleRate, uint32_t maxFrames, int index=-1,
                  const Phrase* audition=nullptr, const GrooveSettings* groove=nullptr) {
    return publishProject(project, sampleRate, maxFrames,index,audition,groove);
  }

  int pushScale(uint8_t root, ScalePreset preset) {
    return pushCommand(kSetScale, root, preset);
  }

  // Same single producer as project publication. Full edits supersede any
  // pending drag. Don't let a preview overtake a still pending full edit.
  int pushRhythm(Project& project,int index,const Phrase& phrase,const GrooveSettings& groove) {
    if (projectPublished_.load(std::memory_order_acquire)>=0) return 0;
    int slot=findFree(rhythmSlots_);
    if (slot<0) return 0;
    auto& edit=rhythmSlots_[slot].value;
    edit.index=index;
    edit.phrase=phrase;
    edit.groove=groove;
    if (phrase.evolve.filling()) edit.fill.prepareFor(project,phrase,phrase.evolve);
    rhythmSlots_[slot].state.store(kPublished,std::memory_order_release);
    int old=rhythmPublished_.exchange(slot,std::memory_order_acq_rel);
    if (old>=0) rhythmSlots_[old].state.store(kFree,std::memory_order_release);
    return 1;
  }
  void discardRhythm() {
    int old=rhythmPublished_.exchange(-1,std::memory_order_acq_rel);
    if (old>=0) rhythmSlots_[old].state.store(kFree,std::memory_order_release);
  }
  static int lastValue(const PhraseRow& row,FXId id) {
    int value=-1;
    for (const auto& fx:row.fx) if (fx.command==id) value=fx.value;
    return value;
  }
  void applyRhythm(ChipNomadState* state) {
    auto& audio=state->audioProject;
    const auto& playback=state->playbackState;
    if (rhythmPublished_.load(std::memory_order_acquire)<0) return;
    int slot=rhythmPublished_.exchange(-1,std::memory_order_acq_rel);
    if (slot<0) return;
    auto& edit=rhythmSlots_[slot].value;
    // Ramp only the held hit, just like Apply and Undo. A later hit uses
    // the normal row path. Do not restart a voice or override another row.
    for (int t=0;t<audio.tracksCount;++t) {
      const auto& track=playback.tracks[t];
      if (track.mode==PlaybackMode::none || track.mode==PlaybackMode::stopped ||
          track.mode==PlaybackMode::phraseRow || soundingPhrase(audio,track,t)!=edit.index) continue;
      const auto& before=audio.phrases[edit.index].rows[track.liveStep];
      const auto& after=edit.phrase.rows[track.liveStep];
      if (before.note!=after.note || before.instrument!=after.instrument) continue;
      for (FXId id:{fxRSN,fxDSN}) {
        const int value=lastValue(after,id);
        if (value!=lastValue(before,id)) changeSend(state,t,id,value);
      }
    }
    evolve.memory.audition(edit.index,audio.phrases[edit.index],edit.phrase,playback);
    evolve.change(edit.index,audio.phrases[edit.index].evolve,edit.phrase.evolve,true);
    audio.phrases[edit.index]=edit.phrase;
    // Return the previous buffers to a producer slot. No allocation or
    // destruction of their storage on the audio thread.
    if (edit.phrase.evolve.filling()) std::swap(evolve.fills[edit.index],edit.fill);
    evolve.invalidateGroups(audio.grooveSettings.pitchKey==edit.groove.pitchKey ? edit.index:-1);
    interaction.invalidate();
    audio.grooveSettings=edit.groove;
    rhythmSlots_[slot].state.store(kFree,std::memory_order_release);
  }

  void discardProject() {
    discardRhythm();
    int old = projectPublished_.exchange(-1, std::memory_order_acq_rel);
    if (old >= 0) releaseProject(old);
    beadsPool_.collect();
    spatialInsertPool_.collect();
    vocoderPool_.collect();
  }

#if defined(ANDROID_BUILD) || defined(TEST)
  // Song start skips empty cells. When an edit fills one, align the idle
  // playhead before the next tick, without replaying the current note or
  // copying another track's voices, modulation or insert state.
  static void joinNewSongTracks(PlaybackState& playback, Project& old, Project& next) {
    if (playback.stopRange.enabled || old.viewMode!=next.viewMode ||
        old.tracksCount!=next.tracksCount) return;
    for (int t=0;t<next.tracksCount;++t) {
      auto& dest=playback.tracks[t];
      if (dest.mode!=PlaybackMode::stopped || dest.queue.mode!=PlaybackMode::none ||
          dest.midiHeld || dest.midiPending) continue;
      for (int i=0;i<next.tracksCount;++i) {
        const auto& clock=playback.tracks[i];
        if (clock.mode!=PlaybackMode::song) continue;
        int row=clock.songRow;
        if (playbackResolvePhraseAt(&old,row,t,0)!=EMPTY_VALUE_16 ||
            playbackResolvePhraseAt(&next,row,t,0)>=PROJECT_MAX_PHRASES) continue;
        dest.mode=PlaybackMode::song;
        dest.songRow=row;
        dest.chainRow=0;
        dest.phraseRow=clock.phraseRow;
        dest.loop=clock.loop;
        dest.frameCounter=clock.frameCounter;
        dest.grooveIdx=clock.grooveIdx;
        dest.pendingGrooveIdx=clock.pendingGrooveIdx;
        dest.grooveRow=clock.grooveRow;
        dest.speedRatio=clock.speedRatio;
        dest.speedPhase=clock.speedPhase;
        break;
      }
    }
  }
#endif

  void applyProject(ChipNomadState* state) {
    // Exchange transfers ownership of this publication exactly once. Claiming
    // by slot state first can mistake a recycled slot for an older publication
    // and strand a stale index in the mailbox; no retry loop belongs here.
    int slot = projectPublished_.exchange(-1, std::memory_order_acq_rel);
    if (slot < 0) return;
    projectSlots_[slot].state.store(kReading, std::memory_order_relaxed);
    auto& snapshot = projectSlots_[slot].value;
    applyClapRuntimes(snapshot);
    attachBeads(state, snapshot);
    attachSpatial(state, snapshot);
    attachVocoders(state, snapshot.vocoders);
    auto refreshModulations = [&](PlaybackTrackState& track) {
      if (track.note.instrument >= PROJECT_MAX_INSTRUMENTS) return;
      for (int i = 0; i < 4; ++i) {
        auto& runtime = track.note.modulation[i];
        const auto* old = runtime.modulation;
        if (!old) continue;
        auto& next = snapshot.project.instruments[track.note.instrument].modulation[i];
        if (old->type == next.type && old->destination == next.destination &&
            !(next.type == ModulationType::Audio && (old->p1 != next.p1 || old->p5 != next.p5)) &&
            !(next.type == ModulationType::Sequence && old->p1 != next.p1) &&
            !(modulationIsTickLFO(next.type) && old->p2 != next.p2)) continue;
        const auto* wavetables = runtime.ayWavetables;
        playbackModInit(&runtime, &next);
        runtime.ayWavetables = wavetables;
        // Keep the stable audio-project address, not the recyclable snapshot.
        runtime.modulation = old;
      }
    };
    for (int t = 0; t < PROJECT_MAX_TRACKS; ++t) {
      refreshModulations(state->playbackState.tracks[t]);
      if (state->playbackState.layerTrackMask & (1u << t))
        for (auto& child : state->playbackState.layerTracks[t]) refreshModulations(child);
    }
#if defined(ANDROID_BUILD) || defined(TEST)
    joinNewSongTracks(state->playbackState,state->audioProject,snapshot.project);
    // A held note survives Apply or Undo. Refresh the latched EQ so that
    // dropping the live overlay doesn't bring back its previous filter.
    for (int t=0;t<snapshot.project.tracksCount;t++) {
      auto& track=state->playbackState.tracks[t];
      // Instrument preview also publishes snapshots, without a Phrase.
      // Only bridge edits to the same sounding sample, never a PCM swap.
      const auto slot = track.note.instrument;
      if (slot < PROJECT_MAX_INSTRUMENTS) {
        const auto& from = state->audioProject.instruments[slot];
        const auto& to = snapshot.project.instruments[slot];
        if (from.type == InstrumentType::Sample && to.type == InstrumentType::Sample) {
          const auto& a = from.chip.sample;
          const auto& b = to.chip.sample;
          if (a.data == b.data && (from.volume != to.volume ||
              a.filterEnabled != b.filterEnabled || a.filterCharacter != b.filterCharacter ||
              a.filterMode != b.filterMode || a.filterSlope24dB != b.filterSlope24dB ||
              a.filterCutoffHz != b.filterCutoffHz || a.filterResonance != b.filterResonance ||
              a.filterColor != b.filterColor || a.ambrResonance != b.ambrResonance)) {
            for (auto* voice : state->sampleVoices[t])
              if (voice) voice->bridgeLiveEdit(snapshot.project.tickRate);
          }
        }
      }
      int ph=soundingPhrase(snapshot.project,track,t);
      if (ph<0 || ph>=PROJECT_MAX_PHRASES) continue;
      const auto& row=snapshot.project.phrases[ph].rows[track.liveStep];
      track.soundingEQ=row.noteEQ;
      // Apply, replacement, Clear and Undo all arrive as project snapshots.
      // Compare only the held step. Never replay a note or reset table FX
      // when an unrelated cell changes.
      if (track.mode==PlaybackMode::none || track.mode==PlaybackMode::stopped ||
          track.mode==PlaybackMode::phraseRow || soundingPhrase(state->audioProject,track,t)!=ph)
        continue;
      const auto& old=state->audioProject.phrases[ph].rows[track.liveStep];
      if (row.note!=old.note || row.instrument!=old.instrument) continue;
      for (FXId id : {fxRSN, fxDSN, fxSCF, fxSRS, fxSVL}) {
        const int value=lastValue(row,id);
        if (value==lastValue(old,id)) continue;
        if (id==fxRSN || id==fxDSN) changeSend(state,t,id,value);
        else changeSampleFX(state,t,id,value);
      }
    }
#endif
    interaction.invalidate();
    interaction.published(snapshot.interactionCommit,snapshot.project.grooveSettings);
    sampleAge.reconcile(state->audioProject,snapshot.project);
    evolve.memory.reconcile(state->audioProject,snapshot.project,snapshot.auditionIndex,state->playbackState,snapshot.appliedEvolve);
    evolve.reconcile(state->audioProject,snapshot.project,snapshot.auditionIndex,snapshot.appliedEvolve);
    publishRows(state->audioProject,snapshot.project);
    for (int id=0;id<PROJECT_MAX_PHRASES;++id)
      if (snapshot.project.phrases[id].evolve.filling()) std::swap(evolve.fills[id],snapshot.fills[id]);
    state->playbackState.blends = &snapshot.blends;
    for (auto& handle : snapshot.beads) handle = {};
    for (auto& handle : snapshot.spatial) handle = {};
    for (auto& handle : snapshot.vocoders) handle = {};
    if (activeProjectSlot_ < 0)
      initialClapRetired_.store(true, std::memory_order_release);
    if (activeProjectSlot_ >= 0)
      projectSlots_[activeProjectSlot_].state.store(kFree, std::memory_order_release);
    activeProjectSlot_ = slot;
  }

  // Called with audio stopped, after old chains have released their leases.
  void initializeBeads(ChipNomadState* state) {
    discardProject();
    if (activeProjectSlot_ >= 0) {
      projectSlots_[activeProjectSlot_].state.store(kFree, std::memory_order_release);
      activeProjectSlot_ = -1;
    }
    for (auto& owner : initialClapInstruments_)
      for (auto& runtime : owner) runtime.reset();
    for (auto& chain : initialClapInserts_)
      for (auto& runtime : chain) runtime.reset();
    initialClapRetired_.store(false, std::memory_order_relaxed);
    initialBlends_.prepare(state->audioProject);
    state->playbackState.blends = &initialBlends_;
    beadsSampleRate_ = (float)state->sampleRate;
    const uint32_t maxFrames = (uint32_t)std::max(4096, state->mixBufferSize / 2);
    prepareClapRuntimeSet(state->audioProject, initialClapInstruments_,
      initialClapInserts_, state->sampleRate, maxFrames);
    for (auto& handle : activeVocoders_) handle = {};
    vocoderPool_.collect();
    spatialInsertPool_.collect();
    BeadsPool::Handle handles[BeadsPool::capacity];
    prepareBeads(state->audioProject, handles);
    attachBeads(state, state->audioProject, handles);
    SpatialInsertPool::Handle spatial[SpatialInsertPool::slots];
    if (!prepareSpatial(state->audioProject, spatial))
      std::fprintf(stderr, "Unable to initialize all spatial inserts\n");
    attachSpatial(state, state->audioProject, spatial);
    VocoderPool::Handle vocoders[VOICE_OWNER_COUNT * 4];
    prepareVocoders(state->audioProject, vocoders);
    attachVocoders(state, vocoders);
  }

  void collectBeads() { beadsPool_.collect(); spatialInsertPool_.collect(); vocoderPool_.collect(); }

  ClapRuntime* clapInstrumentRuntime(int owner, int instrument) {
    if (owner < 0 || owner >= VOICE_OWNER_COUNT ||
        instrument < 0 || instrument >= PROJECT_MAX_INSTRUMENTS) return nullptr;
    if (activeProjectSlot_ >= 0)
      return projectSlots_[activeProjectSlot_].value.clapInstruments[owner][instrument].get();
    return initialClapInstruments_[owner][instrument].get();
  }

  ClapRuntime* clapInsertRuntime(int chain, int slot) {
    if (chain < 0 || chain > PROJECT_MAX_TRACKS || slot < 0 || slot >= 2) return nullptr;
    if (activeProjectSlot_ >= 0)
      return projectSlots_[activeProjectSlot_].value.clapInserts[chain][slot].get();
    return initialClapInserts_[chain][slot].get();
  }

  void serviceClapAudio() {
    if (clapStopRequested_.load(std::memory_order_acquire)) {
      stopActiveClapRuntimes();
      clapStopAcknowledged_.store(clapStopRequested_.load(std::memory_order_relaxed),
        std::memory_order_release);
      return;
    }
    visitActiveClapRuntimes([this](ClapRuntime* runtime) { startClapRuntime(runtime); });
  }

  void stopClapOnAudioThread() {
    stopActiveClapRuntimes();
    const int request = clapStopRequested_.fetch_add(1, std::memory_order_acq_rel) + 1;
    clapStopAcknowledged_.store(request, std::memory_order_release);
  }

  void requestClapStop() {
    const int request = clapStopRequested_.fetch_add(1, std::memory_order_acq_rel) + 1;
    if (clapProcessingCount_.load(std::memory_order_acquire) == 0) {
      clapStopAcknowledged_.store(request, std::memory_order_release);
      return;
    }
    while (clapStopAcknowledged_.load(std::memory_order_acquire) < request)
      std::this_thread::yield();
  }

  void resumeClap() {
    clapStopRequested_.store(0, std::memory_order_release);
    clapStopAcknowledged_.store(0, std::memory_order_release);
  }

  void serviceClapMainThread() {
    if (initialClapRetired_.exchange(false, std::memory_order_acq_rel)) {
      for (auto& owner : initialClapInstruments_)
        for (auto& runtime : owner) runtime.reset();
      for (auto& chain : initialClapInserts_)
        for (auto& runtime : chain) runtime.reset();
    }
    visitCachedClapRuntimes([](ClapRuntime* runtime) {
      if (!runtime) return;
      runtime->plugin->service_main_thread();
      if (runtime->failed.load(std::memory_order_relaxed) &&
          !runtime->reported.exchange(true, std::memory_order_relaxed))
        std::fprintf(stderr, "CLAP processing failed: %s\n", runtime->pluginId.c_str());
    });
  }

  int pushTrackEnabled(const uint8_t enabled[PROJECT_MAX_TRACKS]) {
    uint64_t mask = 0;
    for (int i = 0; i < PROJECT_MAX_TRACKS; ++i)
      if (enabled[i]) mask |= UINT64_C(1) << i;
    settingsDraft_.trackMask = mask;
    return publishSettings();
  }

  void pushLoopRange(LoopRange range) {
    settingsDraft_.loopRange = range;
    settingsDraft_.loopDirty = 1;
    publishSettings();
  }

  void clearLoopRange() {
    memset(&settingsDraft_.loopRange, 0, sizeof(settingsDraft_.loopRange));
    settingsDraft_.loopDirty = 1;
    publishSettings();
  }

  int pushCommand(uint8_t type, int a = 0, int b = 0, int c = 0, int d = 0,
                  const PhraseRow* row = NULL, const InstrumentOPLL* patch = NULL, const InstrumentOPL* opl = NULL, const InstrumentSimpleChip* simple = NULL, const InstrumentDX7* dx7 = NULL, const InstrumentFourOp* fourOp = NULL,const InstrumentSID* sid = NULL, const InstrumentMonk* monk = NULL, uint64_t timestamp = 0) {
    unsigned int head = commandHead_.load(std::memory_order_relaxed);
    unsigned int next = (head + 1) % kCommandCapacity;
    if (next == commandTail_.load(std::memory_order_acquire)) {
      commandOverflow_.fetch_add(1, std::memory_order_relaxed);
      return 0;
    }
    AudioCommand& command = commands_[head];
    command.type = type; command.a = a; command.b = b; command.c = c; command.d = d;
    command.timestamp = timestamp;
    if (row) command.row = *row;
    if (patch) command.patch = *patch;
    if (opl) command.opl = *opl;
    if (simple) command.simple = *simple;
    if (dx7) command.dx7 = *dx7;
    if (fourOp) command.fourOp = *fourOp;
    if (sid) command.sid = *sid;
    if (monk) command.monk = *monk;
    commandHead_.store(next, std::memory_order_release);
    return 1;
  }

  // Timed playback start: a dedicated single-slot handoff (same
  // pattern as the project/settings slots) because the wait time is a
  // full 64-bit host timestamp that does not fit the command's int
  // fields. waitUntilMicros == 0 means "fire immediately" (the caller
  // should use pushCommand(kStartSong) for that instead, but a 0 here
  // degrades to an immediate start too). A later request replaces an
  // earlier pending one.
  int pushPendingStart(int songRow, int chainRow, int loop, uint64_t waitUntilMicros, PlaybackMode mode = PlaybackMode::song, int trackIdx = 0) {
    discardPublishedStart();
    int slot = findFree(pendingStartSlots_);
    if (slot < 0) return 0;
    pendingStartSlots_[slot].value.mode = mode;
    pendingStartSlots_[slot].value.trackIdx = trackIdx;
    pendingStartSlots_[slot].value.songRow = songRow;
    pendingStartSlots_[slot].value.chainRow = chainRow;
    pendingStartSlots_[slot].value.loop = loop;
    pendingStartSlots_[slot].value.waitUntilMicros = waitUntilMicros;
    pendingStartSlots_[slot].state.store(kPublished, std::memory_order_release);
    pendingStartPublished_.store(slot, std::memory_order_release);
    return 1;
  }

  // Audio thread: consume the newest pending timed start, if any.
  int takePendingStart(PendingStart* out) {
    int slot = claim(pendingStartSlots_, pendingStartPublished_);
    if (slot < 0) return 0;
    *out = pendingStartSlots_[slot].value;
    pendingStartSlots_[slot].state.store(kFree, std::memory_order_release);
    return 1;
  }

  // Audio thread only: pick up a newly published timed start (a newer
  // request replaces the held one), then fire whichever pending start is
  // due at this tick frame. The held copy lives in a plain member only
  // the audio thread touches, so no re-publish race is possible.
  void servicePendingStart(PlaybackState* playback, uint64_t dueMicros) {
    PendingStart pending;
    if (takePendingStart(&pending)) {
      heldStart_ = pending;
      heldValid_ = 1;
    }
    if (!heldValid_) return;
    if (heldStart_.waitUntilMicros == 0 || dueMicros >= heldStart_.waitUntilMicros) {
      if (heldStart_.mode == PlaybackMode::chain)
        playbackStartChain(playback, heldStart_.trackIdx, heldStart_.songRow, heldStart_.chainRow, heldStart_.loop);
      else if (heldStart_.mode == PlaybackMode::phrase)
        playbackStartPhrase(playback, heldStart_.trackIdx, heldStart_.songRow, heldStart_.chainRow, heldStart_.loop);
      else
        playbackStartSong(playback, heldStart_.songRow, heldStart_.chainRow, heldStart_.loop);
      heldValid_ = 0;
    }
  }

  // Audio thread only: drop a held (not yet due) timed start. Called when
  // a stop request or an explicit immediate start supersedes it.
  void cancelPendingStart() { heldValid_ = 0; }

  bool applySettings(PlaybackState* playback) {
    int slot = claim(settingsSlots_, settingsPublished_);
    if (slot < 0) return false;
    const Settings& settings = settingsSlots_[slot].value;
    bool trackMaskChanged = false;
    {
      uint64_t mask = settings.trackMask;
      for (int i = 0; i < PROJECT_MAX_TRACKS; ++i) {
        const uint8_t enabled = (mask >> i) & 1;
        if (i < playback->p->tracksCount && playback->trackEnabled[i] != enabled)
          trackMaskChanged = true;
        playback->trackEnabled[i] = enabled;
      }
    }
    if (settings.loopDirty) {
      if (settings.loopRange.enabled) playbackSetLoopRange(playback, settings.loopRange);
      else playbackClearLoopRange(playback);
    }
    settingsSlots_[slot].state.store(kFree, std::memory_order_release);
    return trackMaskChanged;
  }

  void applyCommands(ChipNomadState* state) {
    PlaybackState* playback = &state->playbackState;
    unsigned int tail = commandTail_.load(std::memory_order_relaxed);
    unsigned int head = commandHead_.load(std::memory_order_acquire);
    while (tail != head) {
      const AudioCommand& command = commands_[tail];
      switch (command.type) {
        case kStartSong: playbackStartSong(playback, command.a, command.b, command.c); break;
        case kStartSongIfStopped:
          if (!playbackIsPlaying(playback)) playbackStartSong(playback, command.a, command.b, command.c);
          break;
        case kStartChain: playbackStartChain(playback, command.a, command.b, command.c, command.d); break;
        case kStartPhrase: playbackStartPhrase(playback, command.a, command.b, command.c, command.d); break;
        case kStartPhraseRow: playbackStartPhraseRow(playback, command.a, const_cast<PhraseRow*>(&command.row)); break;
        case kStartPhraseRowFull:
          // Set the bypass AFTER playbackStartPhraseRow: resetTrack inside
          // clears the flag, so setting it first would be undone.
          playbackStartPhraseRow(playback, command.a, const_cast<PhraseRow*>(&command.row));
          playback->tracks[command.a].sliceBypass = 1;
          break;
        case kQueuePhrase: playbackQueuePhrase(playback, command.a, command.b, command.c); break;
        case kStartLiveChain: playbackStartLiveChain(playback, command.a, command.b); break;
        case kQueueLiveChain: playbackQueueLiveChain(playback, command.a, command.b, command.c); break;
        case kLiveFX: {
          if (command.a < 0 || command.a >= playback->p->tracksCount) break;
          auto& track = playback->tracks[command.a];
          if (track.mode == PlaybackMode::none || track.mode == PlaybackMode::stopped) break;
          if (command.b < 0) {
            if (track.mode != PlaybackMode::phraseRow) break;
          } else if (track.mode == PlaybackMode::phraseRow || track.liveSong != command.b ||
                     track.liveChain != command.c || track.liveStep != command.d) break;
          const auto& cell = command.row.fx[0];
          if (cell.command == fxRSN || cell.command == fxDSN) {
            changeSend(state, command.a, cell.command, cell.value);
            break;
          }
          if ((cell.command == fxSCF || cell.command == fxSRS || cell.command == fxSVL) &&
              changeSampleFX(state, command.a, cell.command, cell.value)) break;
          if (cell.command == fxVOL) {
            // Replace the previous offset instead of accumulating each slider event.
            auto& vol = track.note.fx[fxVOL];
            if (vol.isOn) vol.acc -= (int8_t)vol.fxValue;
          }
          initFX(playback, command.a, &cell, nullptr, -1);
          break;
        }
        case kQueueLiveScene:
          for (int t = 0; t < playback->p->tracksCount; ++t) {
            int c = playback->p->song[command.a][t];
            bool absent = c == EMPTY_VALUE_16 ||
              playback->p->chains[c].rows[0].phrase == EMPTY_VALUE_16;
            playbackQueueLiveChain(playback, t, absent ? -1 : command.a, command.b);
          }
          break;
        case kPreviewNote: playbackPreviewNote(playback, command.a, (uint8_t)command.b, (uint8_t)command.c); break;
        case kMonkPreview:
          state->monkPreview->kill();
          state->sidPreview->kill(); state->fourOpPreview->kill(); state->dx7Preview->kill();
          state->opllPreview->kill(); state->oplPreview->kill(); state->simpleChipPreview->kill();
          state->opllPreviewTrack = -1;
          if (command.b && !playbackIsPlaying(playback)) {
            state->opllPreviewTrack = command.a; state->chipPreviewType = InstrumentType::Monk;
            state->monkPreview->configure(&command.monk, 6000, .7f);
            state->monkPreview->noteOn();
          }
          break;
        case 16:
          if(command.b&&!playbackIsPlaying(playback)) {
            state->monkPreview->kill();state->sidPreview->kill();state->fourOpPreview->kill();state->dx7Preview->kill();state->opllPreview->kill();state->oplPreview->kill();state->simpleChipPreview->kill();
            state->opllPreviewTrack=command.a;state->chipPreviewType=InstrumentType::SID;
            state->sidPreview->configure(&command.sid,6000,.7f);state->sidPreview->noteOn();
          }else if(!command.b){state->monkPreview->kill();state->sidPreview->kill();state->opllPreviewTrack=-1;}
          break;
        case 15:
          if(command.b&&!playbackIsPlaying(playback)) {
            state->monkPreview->kill();state->sidPreview->kill();state->fourOpPreview->kill();state->dx7Preview->kill();state->opllPreview->kill();state->oplPreview->kill();state->simpleChipPreview->kill();
            state->opllPreviewTrack=command.a;state->chipPreviewType=(InstrumentType)command.c;
            state->fourOpPreview->configure((InstrumentType)command.c,&command.fourOp,6000,.7f);state->fourOpPreview->noteOn();
          }else if(!command.b){state->monkPreview->kill();state->sidPreview->kill();state->fourOpPreview->kill();state->opllPreviewTrack=-1;}
          break;
        case 14:
          if(command.b&&!playbackIsPlaying(playback)) {
            state->monkPreview->kill();state->sidPreview->kill();state->fourOpPreview->kill();state->dx7Preview->kill();state->opllPreview->kill();state->oplPreview->kill();state->simpleChipPreview->kill();
            state->opllPreviewTrack=command.a;state->chipPreviewType=InstrumentType::DX7;
            state->dx7Preview->voices[0].configure(&command.dx7,6000,.7f);state->dx7Preview->voices[0].noteOn();
          }else if(!command.b){state->monkPreview->kill();state->sidPreview->kill();state->fourOpPreview->kill();state->dx7Preview->kill();state->opllPreviewTrack=-1;}
          break;
        case kSimplePreview:
          if(command.b && !playbackIsPlaying(playback)) {
            state->monkPreview->kill();state->sidPreview->kill();state->fourOpPreview->kill();state->dx7Preview->kill();state->opllPreview->kill();state->oplPreview->kill();state->simpleChipPreview->kill();
            state->opllPreviewTrack=command.a;state->chipPreviewType=(InstrumentType)command.c;
            state->simpleChipPreview->configure((InstrumentType)command.c,&command.simple,6000,.7f);state->simpleChipPreview->noteOn();
          }else if(!command.b){state->simpleChipPreview->kill();state->opllPreviewTrack=-1;}
          break;
        case kOPLPreview:
          if (command.b && !playbackIsPlaying(playback)) {
            state->monkPreview->kill();state->sidPreview->kill();state->fourOpPreview->kill();state->dx7Preview->kill();state->opllPreview->kill(); state->oplPreview->kill();state->simpleChipPreview->kill();state->opllPreviewTrack=command.a;state->chipPreviewType=(InstrumentType)command.c;
            state->oplPreview->configure((InstrumentType)command.c,&command.opl,6000,.7f);state->oplPreview->noteOn();
          } else if (!command.b) {state->oplPreview->kill();state->opllPreviewTrack=-1;}
          break;
        case kChipPreview:
          if (command.b && !playbackIsPlaying(playback)) {
            state->monkPreview->kill();state->sidPreview->kill();state->fourOpPreview->kill();state->dx7Preview->kill();state->opllPreview->kill(); state->oplPreview->kill();state->simpleChipPreview->kill(); state->chipPreviewType = InstrumentType::OPLL; state->opllPreviewTrack = command.a;
            state->opllPreview->configure(&command.patch, 6000, .7f); state->opllPreview->noteOn();
          } else if (!command.b) { state->monkPreview->kill();state->sidPreview->kill();state->fourOpPreview->kill();state->dx7Preview->kill();state->opllPreview->kill(); state->oplPreview->kill();state->simpleChipPreview->kill(); state->opllPreviewTrack = -1; }
          break;
        case kStopPreview: playbackStopPreview(playback, command.a); break;
        case kClearTrackFX: playbackClearTrackFX(playback, command.a); break;
        case kSetScale:
          if (command.a >= 0 && command.a < 12 && command.b >= 0 && command.b < scalePresetCount) {
            playback->scaleRoot = (uint8_t)command.a;
            playback->scalePreset = (ScalePreset)command.b;
          }
          break;
      }
      tail = (tail + 1) % kCommandCapacity;
    }
    commandTail_.store(tail, std::memory_order_release);
  }

  void publishStatus(const PlaybackState* playback, uint64_t linkPhaseTicks, uint64_t linkPhaseTickMicros) {
    int old = statusPublished_.exchange(-1, std::memory_order_acq_rel);
    if (old >= 0) releasePublished(statusSlots_, old);
    int slot = findFree(statusSlots_);
    if (slot < 0) return;
    PlaybackStatus& status = statusSlots_[slot].value;
    memcpy(status.tracks, playback->tracks, sizeof(status.tracks));
    memcpy(status.evolve,evolve.active,sizeof(status.evolve));
    if (playback->p) for (int t=0;t<PROJECT_MAX_TRACKS;++t)
      evolve.memory.publish(t,*playback->p,status.evolve[t]);
    memcpy(status.interactionDecision,interaction.decisions,sizeof(status.interactionDecision));
    memcpy(status.interactionLevel,interaction.last,sizeof(status.interactionLevel));
    memcpy(status.lastAge, sampleAge.last, sizeof(status.lastAge));
    for (int track = 0; track < PROJECT_MAX_TRACKS; ++track)
      for (int lane = 0; lane < INSTRUMENT_LAYER_COUNT; ++lane) {
        const PlaybackTrackState& source = playback->layerTracks[track][lane];
        PlaybackLayerStatus& target = status.layerTracks[track][lane];
        target.instrument = source.note.instrument;
        target.liveInstrument = source.liveInstrument;
        memcpy(target.liveControls, source.liveControls, sizeof(target.liveControls));
      }
    memcpy(status.trackEnabled, playback->trackEnabled, sizeof(status.trackEnabled));
    status.isPlaying = playbackIsPlaying(const_cast<PlaybackState*>(playback));
    status.transportPlaying = playbackTransportIsPlaying(playback);
    status.blendError = playback->blendError;
    status.blendErrorCount = playback->blendErrorCount;
    status.linkPhaseTicks = linkPhaseTicks;
    status.linkPhaseTickMicros = linkPhaseTickMicros;
    statusSlots_[slot].state.store(kPublished, std::memory_order_release);
    statusPublished_.store(slot, std::memory_order_release);
  }

  int readStatus(PlaybackStatus* status) {
    int slot = claim(statusSlots_, statusPublished_);
    if (slot < 0) return 0;
    *status = statusSlots_[slot].value;
    statusSlots_[slot].state.store(kFree, std::memory_order_release);
    return 1;
  }

  int commandOverflow() const { return commandOverflow_.load(std::memory_order_relaxed) != 0; }
  void setRenderBufferOverflow() { renderBufferOverflow_.store(1, std::memory_order_relaxed); }
  int renderBufferOverflow() const { return renderBufferOverflow_.load(std::memory_order_relaxed); }

 private:
  enum { kFree, kPublished, kReading };
  template <typename T> struct Slot { T value; std::atomic<int> state{kFree}; };
  struct Settings { uint64_t trackMask = ~UINT64_C(0); LoopRange loopRange{}; uint8_t loopDirty = 0; };
  struct RhythmEdit { int index; Phrase phrase; GrooveSettings groove; evolveFill::Plan fill; };
  struct ProjectSnapshot {
    Project project{};
    evolveFill::Plan fills[PROJECT_MAX_PHRASES]{};
    uint32_t interactionCommit=0;
    int auditionIndex=-1,appliedEvolve=-1;
    PreparedBlends blends;
    BeadsPool::Handle beads[BeadsPool::capacity];
    SpatialInsertPool::Handle spatial[SpatialInsertPool::slots];
    VocoderPool::Handle vocoders[VOICE_OWNER_COUNT * 4];
    std::shared_ptr<ClapRuntime> clapInstruments[VOICE_OWNER_COUNT][PROJECT_MAX_INSTRUMENTS];
    std::shared_ptr<ClapRuntime> clapInserts[PROJECT_MAX_TRACKS + 1][2];
  };
  struct AudioCommand { uint8_t type; int a, b, c, d; uint64_t timestamp; PhraseRow row; InstrumentOPLL patch; InstrumentOPL opl; InstrumentSimpleChip simple; InstrumentDX7 dx7; InstrumentFourOp fourOp; InstrumentSID sid; InstrumentMonk monk; };
  // kStartPhraseRowFull is appended after upstream's preview commands so the
  // raw command IDs 14/15/16 used by applyCommands keep their meaning.
  enum CommandType { kStartSong, kStartChain, kStartPhrase, kStartPhraseRow, kQueuePhrase, kPreviewNote, kStopPreview, kClearTrackFX, kStartLiveChain, kQueueLiveChain, kSetScale, kChipPreview, kOPLPreview, kSimplePreview, kStartPhraseRowFull = 17, kStartSongIfStopped, kMonkPreview, kQueueLiveScene, kLiveFX };
  static constexpr unsigned int kSlotCount = 3;
  static constexpr unsigned int kCommandCapacity = 64;
  struct MidiRecordCommand { int a, b, c, d; uint64_t timestamp; };
  MidiRecordCommand midiRecords_[kCommandCapacity]{};
  MidiRecordCommand midiInputs_[kCommandCapacity]{};
  std::atomic<unsigned> midiHead_{0}, midiTail_{0};
  unsigned midiRecordCount_ = 0;
  std::atomic<unsigned> midiReleaseMask_{0};

  template <typename T> static int findFree(Slot<T> slots[kSlotCount]) {
    for (unsigned int i = 0; i < kSlotCount; ++i) {
      int expected = kFree;
      if (slots[i].state.compare_exchange_strong(expected, kReading, std::memory_order_acq_rel)) return (int)i;
    }
    return -1;
  }
  template <typename T> static void releasePublished(Slot<T> slots[kSlotCount], int slot) {
    int expected = kPublished;
    slots[slot].state.compare_exchange_strong(expected, kFree, std::memory_order_acq_rel);
  }
  template <typename T> static int claim(Slot<T> slots[kSlotCount], std::atomic<int>& published) {
    int slot = published.load(std::memory_order_acquire);
    while (slot >= 0) {
      int expected = kPublished;
      if (slots[slot].state.compare_exchange_strong(expected, kReading, std::memory_order_acq_rel)) {
        int publishedSlot = slot;
        published.compare_exchange_strong(publishedSlot, -1, std::memory_order_acq_rel);
        return slot;
      }
      slot = published.load(std::memory_order_acquire);
    }
    return -1;
  }
  int publishProject(const Project& project, int sampleRate, uint32_t maxFrames, int index, const Phrase* audition, const GrooveSettings* groove) {
    int slot = findFree(projectSlots_);
    if (slot < 0) {
      int superseded = projectPublished_.exchange(-1, std::memory_order_acq_rel);
      if (superseded >= 0) releaseProject(superseded);
      slot = findFree(projectSlots_);
      if (slot < 0) return 0;
    }
    publishRows(projectSlots_[slot].value.project,project);
    projectSlots_[slot].value.auditionIndex=audition ? index:-1;
    projectSlots_[slot].value.appliedEvolve=audition ? -1:index;
    projectSlots_[slot].value.interactionCommit=interaction.publication();
    auto& snapshot=projectSlots_[slot].value.project;
    if (audition && index>=0 && index<PROJECT_MAX_PHRASES) snapshot.phrases[index]=*audition;
    if (groove) snapshot.grooveSettings=*groove;
    EvolveMemory::planFills(snapshot,projectSlots_[slot].value.fills);
    projectSlots_[slot].value.blends.prepare(snapshot);
    prepareClapRuntimeSet(project, projectSlots_[slot].value.clapInstruments,
      projectSlots_[slot].value.clapInserts, sampleRate, maxFrames);
    prepareBeads(project, projectSlots_[slot].value.beads);
    if (!prepareSpatial(project, projectSlots_[slot].value.spatial)) {
      for (auto& handle : projectSlots_[slot].value.beads) handle = {};
      for (auto& handle : projectSlots_[slot].value.spatial) handle = {};
      projectSlots_[slot].state.store(kFree, std::memory_order_release);
      spatialInsertPool_.collect();
      beadsPool_.collect();
      return 0;
    }
    prepareVocoders(project, projectSlots_[slot].value.vocoders);
    projectSlots_[slot].state.store(kPublished, std::memory_order_release);
    discardRhythm();
    int old = projectPublished_.exchange(slot, std::memory_order_acq_rel);
    if (old >= 0) releaseProject(old);
    beadsPool_.collect();
    spatialInsertPool_.collect();
    vocoderPool_.collect();
    return 1;
  }
  void releaseProject(int slot) {
    int expected = kPublished;
    if (projectSlots_[slot].state.compare_exchange_strong(expected, kReading, std::memory_order_acq_rel)) {
      for (auto& handle : projectSlots_[slot].value.beads) handle = {};
      for (auto& handle : projectSlots_[slot].value.spatial) handle = {};
      for (auto& handle : projectSlots_[slot].value.vocoders) handle = {};
      projectSlots_[slot].state.store(kFree, std::memory_order_release);
    }
  }
    using ClapRuntimePtr = std::shared_ptr<ClapRuntime>;
    using ClapInstrumentSet = ClapRuntimePtr[VOICE_OWNER_COUNT][PROJECT_MAX_INSTRUMENTS];
    using ClapInsertSet = ClapRuntimePtr[PROJECT_MAX_TRACKS + 1][2];

    static void reportClapError(const char* pluginId, const std::string& error) {
      std::fprintf(stderr, "CLAP %s: %s\n", pluginId && *pluginId ? pluginId : "(unknown)",
        error.c_str());
    }

    ClapRuntimePtr createClapRuntime(const ClapPluginConfig& config,
        const chipnomad::clap_host::Descriptor& descriptor, bool instrument,
        int sampleRate, uint32_t maxFrames) {
      std::string error;
      auto plugin = chipnomad::clap_host::Plugin::open(descriptor.path, descriptor.id, &error);
      if (!plugin) {
        reportClapError(descriptor.id.c_str(), error);
        return {};
      }
      if (config.stateSize) {
        if (config.stateSize > CLAP_STATE_CAPACITY) {
          reportClapError(descriptor.id.c_str(), "saved state exceeds the supported size");
          return {};
        }
        std::vector<uint8_t> bytes(config.stateSize);
        if (!clapStateCopy(config.stateHandle, bytes.data(), config.stateSize) ||
            !plugin->load_state(bytes)) {
          reportClapError(descriptor.id.c_str(), "unable to restore saved plugin state");
          return {};
        }
      }
      auto parameters = plugin->parameters();
      auto runtime = std::make_shared<ClapRuntime>();
      runtime->pluginId = descriptor.id;
      runtime->path = descriptor.path;
      runtime->stateHandle = config.stateHandle;
      runtime->stateSize = config.stateSize;
      runtime->sampleRate = sampleRate;
      runtime->maxFrames = maxFrames;
      runtime->instrument = instrument;
      runtime->plugin = std::move(plugin);
      runtime->parameterRanges.reserve(parameters.size());
      for (const auto& parameter : parameters)
        runtime->parameterRanges.push_back({parameter.id, parameter.min_value, parameter.max_value});
      std::sort(runtime->parameterRanges.begin(), runtime->parameterRanges.end(),
        [](const auto& a, const auto& b) { return a.id < b.id; });
      runtime->inputLeft.resize(maxFrames);
      runtime->inputRight.resize(maxFrames);
      runtime->outputLeft.resize(maxFrames);
      runtime->outputRight.resize(maxFrames);
      if (!runtime->plugin->activate(sampleRate, maxFrames,
          ClapRuntime::eventCapacity + CLAP_INSTRUMENT_PARAMETER_COUNT +
            CLAP_ADSR_PARAMETER_COUNT)) {
        reportClapError(descriptor.id.c_str(), "plugin activation failed for the current audio format");
        return {};
      }
      return runtime;
    }

    ClapRuntimePtr prepareClapRuntime(const ClapPluginConfig& config, bool instrument,
        ClapRuntimePtr& cached, std::vector<chipnomad::clap_host::Descriptor>& descriptors,
        bool& scanned, int sampleRate, uint32_t maxFrames) {
      if (!config.pluginId[0] || sampleRate <= 0 || !maxFrames) {
        cached.reset();
        return {};
      }
      if (cached && cached->pluginId == config.pluginId &&
          cached->stateHandle == config.stateHandle && cached->stateSize == config.stateSize &&
          cached->sampleRate == sampleRate && cached->maxFrames == maxFrames)
        return cached;

      if (!scanned) {
        descriptors = chipnomad::clap_host::scan();
        scanned = true;
      }
      const auto& available = descriptors;
      auto descriptor = std::find_if(available.begin(), available.end(), [&](const auto& item) {
        return item.id == config.pluginId &&
          (instrument ? item.instrument : item.audio_effect);
      });
      if (descriptor == available.end()) {
        reportClapError(config.pluginId, instrument ? "instrument plugin was not found" :
          "effect plugin was not found");
        cached.reset();
        return {};
      }
      cached = createClapRuntime(config, *descriptor, instrument, sampleRate, maxFrames);
      return cached;
    }

    void prepareClapRuntimeSet(const Project& project, ClapInstrumentSet& instruments,
        ClapInsertSet& inserts, int sampleRate, uint32_t maxFrames) {
      std::vector<chipnomad::clap_host::Descriptor> descriptors;
      bool scanned = false;
      bool layered[PROJECT_MAX_INSTRUMENTS][INSTRUMENT_LAYER_COUNT]{};
      for (const auto& instrument : project.instruments) {
        if (instrument.type != InstrumentType::Layer) continue;
        for (int lane = 0; lane < INSTRUMENT_LAYER_COUNT; ++lane) {
          const uint8_t child = instrument.chip.layer.entries[lane].instrument;
          if (child < PROJECT_MAX_INSTRUMENTS &&
              project.instruments[child].type == InstrumentType::Clap)
            layered[child][lane] = true;
        }
      }
      for (int owner = 0; owner < VOICE_OWNER_COUNT; ++owner) {
        const int lane = owner < PROJECT_MAX_TRACKS ? -1 :
          (owner - PROJECT_MAX_TRACKS) % INSTRUMENT_LAYER_COUNT;
        const int track = owner < PROJECT_MAX_TRACKS ? owner :
          (owner - PROJECT_MAX_TRACKS) / INSTRUMENT_LAYER_COUNT;
        const bool ownerUsed = track < project.tracksCount &&
          (lane < 0 || std::any_of(layered, layered + PROJECT_MAX_INSTRUMENTS,
            [lane](const auto& perLane) { return perLane[lane]; }));
        for (int instrument = 0; instrument < PROJECT_MAX_INSTRUMENTS; ++instrument) {
          const auto& config = project.instruments[instrument];
          if (ownerUsed && config.type == InstrumentType::Clap &&
              (lane < 0 || layered[instrument][lane])) {
            instruments[owner][instrument] = prepareClapRuntime(config.chip.clap, true,
              cachedClapInstruments_[owner][instrument], descriptors, scanned, sampleRate, maxFrames);
          } else {
            cachedClapInstruments_[owner][instrument].reset();
            instruments[owner][instrument].reset();
          }
        }
      }
      for (int chain = 0; chain <= PROJECT_MAX_TRACKS; ++chain) {
        const auto* configs = chain == PROJECT_MAX_TRACKS
          ? project.masterInserts : project.trackInserts[chain];
        for (int slot = 0; slot < 2; ++slot) {
          if (configs[slot].module == insertClap) {
            inserts[chain][slot] = prepareClapRuntime(configs[slot].clap, false,
              cachedClapInserts_[chain][slot], descriptors, scanned, sampleRate, maxFrames);
          } else {
            cachedClapInserts_[chain][slot].reset();
            inserts[chain][slot].reset();
          }
        }
      }
    }

    template <typename Callback>
    void visitCachedClapRuntimes(Callback callback) {
      for (auto& owner : cachedClapInstruments_)
        for (auto& runtime : owner) callback(runtime.get());
      for (auto& chain : cachedClapInserts_)
        for (auto& runtime : chain) callback(runtime.get());
    }

    template <typename Callback>
    void visitActiveClapRuntimes(Callback callback) {
      if (activeProjectSlot_ >= 0) {
        auto& snapshot = projectSlots_[activeProjectSlot_].value;
        for (auto& owner : snapshot.clapInstruments)
          for (auto& runtime : owner) callback(runtime.get());
        for (auto& chain : snapshot.clapInserts)
          for (auto& runtime : chain) callback(runtime.get());
      } else {
        for (auto& owner : initialClapInstruments_)
          for (auto& runtime : owner) callback(runtime.get());
        for (auto& chain : initialClapInserts_)
          for (auto& runtime : chain) callback(runtime.get());
      }
    }

    void startClapRuntime(ClapRuntime* runtime) {
      if (!runtime || runtime->failed.load(std::memory_order_relaxed) ||
          runtime->processing.load(std::memory_order_relaxed)) return;
      if (runtime->plugin->start()) {
        runtime->processing.store(true, std::memory_order_release);
        clapProcessingCount_.fetch_add(1, std::memory_order_release);
      } else {
        runtime->failed.store(true, std::memory_order_relaxed);
      }
    }

    void stopClapRuntime(ClapRuntime* runtime) {
      if (runtime && runtime->processing.exchange(false, std::memory_order_acq_rel)) {
        runtime->plugin->stop();
        clapProcessingCount_.fetch_sub(1, std::memory_order_release);
      }
    }

    void stopActiveClapRuntimes() {
      visitActiveClapRuntimes([this](ClapRuntime* runtime) { stopClapRuntime(runtime); });
    }

    void applyClapRuntimes(const ProjectSnapshot& next) {
      auto stopChanged = [this](ClapRuntime* previous, ClapRuntime* current) {
        if (previous != current && previous && previous->processing.exchange(false,
            std::memory_order_acq_rel)) {
          previous->plugin->stop();
          clapProcessingCount_.fetch_sub(1, std::memory_order_release);
        }
      };
      auto startChanged = [this](ClapRuntime* previous, ClapRuntime* current) {
        if (previous != current && current &&
            !clapStopRequested_.load(std::memory_order_acquire))
          startClapRuntime(current);
      };
      for (int owner = 0; owner < VOICE_OWNER_COUNT; ++owner)
        for (int instrument = 0; instrument < PROJECT_MAX_INSTRUMENTS; ++instrument) {
          ClapRuntime* previous = activeProjectSlot_ >= 0
            ? projectSlots_[activeProjectSlot_].value.clapInstruments[owner][instrument].get()
            : initialClapInstruments_[owner][instrument].get();
          ClapRuntime* current = next.clapInstruments[owner][instrument].get();
          stopChanged(previous, current);
          startChanged(previous, current);
        }
      for (int chain = 0; chain <= PROJECT_MAX_TRACKS; ++chain)
        for (int slot = 0; slot < 2; ++slot) {
          ClapRuntime* previous = activeProjectSlot_ >= 0
            ? projectSlots_[activeProjectSlot_].value.clapInserts[chain][slot].get()
            : initialClapInserts_[chain][slot].get();
          ClapRuntime* current = next.clapInserts[chain][slot].get();
          stopChanged(previous, current);
          startChanged(previous, current);
        }
    }
  void prepareVocoders(const Project& project, VocoderPool::Handle* handles) {
    bool direct[4] = {}, layered[4] = {};
    for (const auto& instrument : project.instruments) {
      for (int m = 0; m < 4; ++m) {
        const auto& mod = instrument.modulation[m];
        if (mod.type == ModulationType::Audio && mod.destination &&
            audioModulationMode(mod) == AudioModulationMode::vocoder &&
            audioModulationModeSupported(instrument.type, AudioModulationMode::vocoder))
          direct[m] = true;
      }
      if (instrument.type != InstrumentType::Layer) continue;
      for (const auto& child : instrument.chip.layer.entries) {
        if (child.instrument >= PROJECT_MAX_INSTRUMENTS) continue;
        const auto& target = project.instruments[child.instrument];
        for (int m = 0; m < 4; ++m) {
          const auto& mod = target.modulation[m];
          if (mod.type == ModulationType::Audio && mod.destination &&
              audioModulationMode(mod) == AudioModulationMode::vocoder &&
              audioModulationModeSupported(target.type, AudioModulationMode::vocoder))
            layered[m] = true;
        }
      }
    }
    for (int owner = 0; owner < VOICE_OWNER_COUNT; ++owner)
      for (int m = 0; m < 4; ++m)
        handles[owner * 4 + m] = beadsSampleRate_ > 0 &&
          (owner < PROJECT_MAX_TRACKS ? owner : (owner - PROJECT_MAX_TRACKS) / INSTRUMENT_LAYER_COUNT) < project.tracksCount &&
          (owner < PROJECT_MAX_TRACKS ? direct[m] : layered[m])
          ? vocoderPool_.prepare(owner * 4 + m, beadsSampleRate_) : VocoderPool::Handle{};
  }
  void attachVocoders(ChipNomadState* state, const VocoderPool::Handle* handles) {
    for (int owner = 0; owner < VOICE_OWNER_COUNT; ++owner)
      for (int m = 0; m < 4; ++m) {
        const int index = owner * 4 + m;
        auto* next = handles[index].get();
        if (state->audioVocoders[owner][m] != next) state->audioCrossState[owner][m] = {};
        activeVocoders_[index] = handles[index];
        state->audioVocoders[owner][m] = next;
      }
  }
  void prepareBeads(const Project& project, BeadsPool::Handle* handles) {
    for (int chain = 0; chain <= PROJECT_MAX_TRACKS; ++chain) {
      const auto* config = chain == PROJECT_MAX_TRACKS ? project.masterInserts : project.trackInserts[chain];
      for (int slot = 0; slot < 2; ++slot) {
        int index = chain * 2 + slot;
        handles[index] = config[slot].module == insertBeads && beadsSampleRate_ > 0
            ? beadsPool_.prepare(index, beadsSampleRate_) : BeadsPool::Handle{};
      }
    }
  }
  bool prepareSpatial(const Project& project, SpatialInsertPool::Handle* handles) {
    for (int chain = 0; chain <= PROJECT_MAX_TRACKS; ++chain) {
      const auto* config = chain == PROJECT_MAX_TRACKS ? project.masterInserts : project.trackInserts[chain];
      for (int slot = 0; slot < 2; ++slot) {
        const int index = chain * 2 + slot;
        handles[index] = insertSpatialModule(config[slot].module) && beadsSampleRate_ > 0
          ? spatialInsertPool_.prepare(index, config[slot].module, beadsSampleRate_)
          : SpatialInsertPool::Handle{};
        if (insertSpatialModule(config[slot].module) && beadsSampleRate_ > 0 && !handles[index])
          return false;
      }
    }
    return true;
  }
  static void attachBeads(ChipNomadState* state, const Project& project, const BeadsPool::Handle* handles) {
    for (int chain = 0; chain <= PROJECT_MAX_TRACKS; ++chain) {
      auto* target = chain == PROJECT_MAX_TRACKS ? state->masterInsertChain : state->insertChains[chain];
      const auto* config = chain == PROJECT_MAX_TRACKS ? project.masterInserts : project.trackInserts[chain];
      if (!target) continue;
      for (int slot = 0; slot < 2; ++slot) {
        // A removed Beads keeps its lease until resetDSP completes the fade.
        if (config[slot].module == insertBeads) target->attachBeads(slot, handles[chain * 2 + slot]);
      }
    }
  }
  static void attachSpatial(ChipNomadState* state, const Project& project,
                            const SpatialInsertPool::Handle* handles) {
    for (int chain = 0; chain <= PROJECT_MAX_TRACKS; ++chain) {
      auto* target = chain == PROJECT_MAX_TRACKS ? state->masterInsertChain : state->insertChains[chain];
      const auto* config = chain == PROJECT_MAX_TRACKS ? project.masterInserts : project.trackInserts[chain];
      if (!target) continue;
      for (int slot = 0; slot < 2; ++slot)
        if (insertSpatialModule(config[slot].module))
          target->attachSpatial(slot, handles[chain * 2 + slot]);
    }
  }
  static void attachBeads(ChipNomadState* state, const ProjectSnapshot& snapshot) {
    attachBeads(state, snapshot.project, snapshot.beads);
  }
  static void attachSpatial(ChipNomadState* state, const ProjectSnapshot& snapshot) {
    attachSpatial(state, snapshot.project, snapshot.spatial);
  }
  int publishSettings() {
    int old = settingsPublished_.exchange(-1, std::memory_order_acq_rel);
    if (old >= 0) releasePublished(settingsSlots_, old);
    int slot = findFree(settingsSlots_);
    if (slot < 0) return 0;
    settingsSlots_[slot].value = settingsDraft_;
    settingsSlots_[slot].state.store(kPublished, std::memory_order_release);
    settingsPublished_.store(slot, std::memory_order_release);
    return 1;
  }
  // Declared before snapshots so handles are destroyed before their pool.
  BeadsPool beadsPool_;
  SpatialInsertPool spatialInsertPool_;
  VocoderPool vocoderPool_;
  VocoderPool::Handle activeVocoders_[VOICE_OWNER_COUNT * 4];
  float beadsSampleRate_ = 0;
  Slot<ProjectSnapshot> projectSlots_[kSlotCount];
  Slot<RhythmEdit> rhythmSlots_[kSlotCount];
  std::atomic<int> rhythmPublished_{-1};
  PreparedBlends initialBlends_;
  int activeProjectSlot_ = -1;
  ClapRuntimePtr initialClapInstruments_[VOICE_OWNER_COUNT][PROJECT_MAX_INSTRUMENTS];
  ClapRuntimePtr initialClapInserts_[PROJECT_MAX_TRACKS + 1][2];
  ClapRuntimePtr cachedClapInstruments_[VOICE_OWNER_COUNT][PROJECT_MAX_INSTRUMENTS];
  ClapRuntimePtr cachedClapInserts_[PROJECT_MAX_TRACKS + 1][2];
  std::atomic<int> clapProcessingCount_{0};
  std::atomic<int> clapStopRequested_{0};
  std::atomic<int> clapStopAcknowledged_{0};
  std::atomic<bool> initialClapRetired_{false};
  Slot<Settings> settingsSlots_[kSlotCount];
  Slot<PlaybackStatus> statusSlots_[kSlotCount];
  Slot<PendingStart> pendingStartSlots_[kSlotCount];
  Settings settingsDraft_;
  std::atomic<int> stopRequested_{0};
  std::atomic<int> projectPublished_{-1};
  std::atomic<int> settingsPublished_{-1};
  std::atomic<int> statusPublished_{-1};
  std::atomic<int> pendingStartPublished_{-1};
  // Audio-thread-only held timed start (see servicePendingStart).
  PendingStart heldStart_ = {};
  int heldValid_ = 0;
  AudioCommand commands_[kCommandCapacity] = {};
  std::atomic<unsigned int> commandHead_{0};
  std::atomic<unsigned int> commandTail_{0};
  std::atomic<int> commandOverflow_{0};
  std::atomic<int> renderBufferOverflow_{0};
};

static int16_t motionRecordLast[PROJECT_MAX_TRACKS][fxTotalCount][7];
static int motionRecordLastMode = -1;
static MotionRecordEvent midiCCEraseLast[PROJECT_MAX_TRACKS];
static bool midiCCEraseLastValid[PROJECT_MAX_TRACKS];

static int slewEngineFX(PlaybackTrackState* track, FX fx, int target) {
  int index = (int)fx;
  if (track->slewTarget[index] < 0) {
    track->slewCurrent[index] = target;
    track->slewTarget[index] = target;
  } else if (track->slewTarget[index] != target) {
    track->slewTarget[index] = target;
    track->slewRemaining[index] = track->slewTicks;
  }
  if (!track->slewTicks) {
    track->slewCurrent[index] = target;
    track->slewRemaining[index] = 0;
  } else if (track->slewRemaining[index]) {
    int distance = target - track->slewCurrent[index];
    int step = distance / track->slewRemaining[index];
    if (!step && distance) step = distance < 0 ? -1 : 1;
    track->slewCurrent[index] += step;
    track->slewRemaining[index]--;
  }
  return track->slewCurrent[index];
}

static void resetMotionRecordLast(void) {
  for (int track = 0; track < PROJECT_MAX_TRACKS; ++track)
    for (int fx = 0; fx < fxTotalCount; ++fx)
      for(auto& v:motionRecordLast[track][fx])v=-1;
}

static int motionDestinationFX(ChipNomadState* state, int trackIdx, const Instrument* instrument, const PlaybackTrackState* track,
                               int destination, FX* fx, int* base, int* range,
                               InstrumentMotionValue* value,int* fmOperator = nullptr) {
  if(fmOperator)*fmOperator=0;
  int insert = instrumentGenericModDestination(instrument->type, destination) - genericModFirstInsert;
  if (insert >= 0 && insert < 16) {
    int slot = insert / 8, p = insert % 8;
    const auto& c = state->audioProject.trackInserts[trackIdx][slot];
    int mode = track->inserts.valid[slot] & 1 ? track->inserts.values[slot][0] : c.values[0];
    if (!insertParameterModulatable(c.module, p, mode)) return 0;
    *fx = (FX)(fxF11 + insert);
    *base = track->inserts.valid[slot] & (1 << p) ? track->inserts.values[slot][p] : c.values[p];
    *range = insertParameterMaximum(c.module, p);
    *value = InstrumentMotionValue::raw;
    return 1;
  }
  FXId rawFX;
  if (!instrumentMotionDestination(instrument, destination, &rawFX, base, range, value)) return 0;
  *fx = (FX)rawFX;
  if (*fx == fxTPN) *base = state->audioProject.trackPan[trackIdx];
  int direct,op;
  int generic=instrumentGenericModDestination(instrument->type,destination);
  if(nativeFMModTarget(generic,&direct,&op)&&direct>=fxOAR&&direct<=fxLEN) {
    int current=direct>=fxLFR?track->note.nativeFMCurrent.global[direct-fxLFR]:track->note.nativeFMCurrent.operators[op][direct-fxOAR];
    if(current)*base=current-1;
    if(fmOperator&&direct<=fxOE4)*fmOperator=op+1;
    return 1;
  }
  if (track->note.fx[*fx].isOn)
    *base = *value == InstrumentMotionValue::cutoff
      ? (int)instrumentFXCutoff(track->note.fx[*fx].fxValue)
      : track->note.fx[*fx].fxValue;
  return 1;
}

static int motionFXValue(int value, InstrumentMotionValue kind) {
  if (kind == InstrumentMotionValue::speed) return clampInt(value, 0, 500) * 255 / 500;
  if (kind == InstrumentMotionValue::cutoff) return filterControlFromCutoff((float)clampInt(value, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ));
  return clampInt(value, 0, 255);
}

static int motionPhraseLocation(ChipNomadState* state, int trackIdx, uint16_t* phrase, uint8_t* row) {
  PlaybackTrackState* track = &state->playbackState.tracks[trackIdx];
  Project* project = &state->audioProject;
  if (track->mode == PlaybackMode::stopped || track->mode == PlaybackMode::phraseRow ||
      track->songRow < 0 || track->songRow >= PROJECT_MAX_LENGTH ||
      track->chainRow < 0 || track->chainRow >= PROJECT_MAX_LENGTH ||
      track->phraseRow < 0 || track->phraseRow >= PHRASE_STEPS) return 0;
  uint16_t chain = project->song[track->songRow][trackIdx];
  if (chain == EMPTY_VALUE_16 || chain >= PROJECT_MAX_CHAINS) return 0;
  *phrase = project->chains[chain].rows[track->chainRow].phrase;
  if (*phrase == EMPTY_VALUE_16 || *phrase >= PROJECT_MAX_PHRASES) return 0;
  *row = (uint8_t)project->phrases[*phrase].sourceStep(track->phraseRow,track->cyclePhase);
  return 1;
}

static void rebaseMotionRecordRate(ChipNomadState* state) {
  for (int trackIdx = 0; trackIdx < state->audioProject.tracksCount; ++trackIdx) {
    PlaybackTrackState* track = &state->playbackState.tracks[trackIdx];
    if (track->note.instrument == EMPTY_VALUE_8) continue;
    Instrument* instrument = &state->audioProject.instruments[track->note.instrument];
    for (int slot = 0; slot < 4; ++slot) {
      PlaybackModState* modulation = &track->note.modulation[slot];
      if (!modulation->modulation || modulation->modulation->type != ModulationType::StickRate) continue;
      FX fx;
      int base, range, fmOperator=0; InstrumentMotionValue value;
      if (!motionDestinationFX(state, trackIdx, instrument, track, modulation->modulation->destination, &fx, &base, &range, &value,&fmOperator)) continue;
      int delta = playbackModScaleToRange(modulation->outValue, range);
      if (range == 16384) delta /= 129;
      if(fx>=fxOAR&&fx<=fxLEN) {
        NativeFXInfo info{};if(!instrumentNativeFXInfo(instrument,fx,&info,std::max(0,fmOperator-1)))continue;
        int v=clampInt(base+delta,info.minimum,info.maximum)+1;
        if(fmOperator)track->note.nativeFM.operators[fmOperator-1][fx-fxOAR]=track->note.nativeFMCurrent.operators[fmOperator-1][fx-fxOAR]=v;
        else track->note.nativeFM.global[fx-fxLFR]=track->note.nativeFMCurrent.global[fx-fxLFR]=v;
      } else if (fx >= fxF11 && fx <= fxF28) {
        int a=fx-fxF11, slot=a/8, p=a%8;
        track->inserts.values[slot][p]=insertClamp(state->audioProject.trackInserts[trackIdx][slot].module,p,base+delta);
        track->inserts.valid[slot]|=1<<p;
      } else {
        track->note.fx[fx].isOn = 1;
        track->note.fx[fx].fxValue = motionFXValue(base + delta, value);
      }
      state->playbackState.liveStickRate[track->note.instrument][slot] = 0;
      modulation->outValue = 0;
    }
  }
}

static void motionRecordFrame(ChipNomadState* state) {
  if (chipnomadMotionTakeRateReset())
    rebaseMotionRecordRate(state);
  int mode = chipnomadMotionMode();
  if (mode != motionRecordLastMode) {
    resetMotionRecordLast();
    for (auto& valid : midiCCEraseLastValid) valid = false;
    motionRecordLastMode = mode;
  }
  if (!mode) return;

  const bool eraseMidiCC = mode == 2 && chipnomadMidiCCEraseEnabled();
  for (int trackIdx = 0; trackIdx < state->audioProject.tracksCount; ++trackIdx) {
    PlaybackTrackState* track = &state->playbackState.tracks[trackIdx];
    if (track->note.instrument == EMPTY_VALUE_8 && !eraseMidiCC) continue;
    uint16_t phrase;
    uint8_t row;
    if (!motionPhraseLocation(state, trackIdx, &phrase, &row)) continue;
    if (eraseMidiCC) {
      MotionRecordEvent event = {phrase, row, FX_ID_EMPTY, 0, motionRecordEraseMidiCC,
                                 (uint8_t)trackIdx, track->note.instrument};
      const auto& last = midiCCEraseLast[trackIdx];
      if (!midiCCEraseLastValid[trackIdx] || last.phrase != phrase || last.row != row ||
          last.instrument != event.instrument) {
        if (chipnomadMotionPushEvent(event)) {
          midiCCEraseLast[trackIdx] = event;
          midiCCEraseLastValid[trackIdx] = true;
        } else chipnomadMotionSetOverflow();
      }
    } else midiCCEraseLastValid[trackIdx] = false;
    if (track->note.instrument == EMPTY_VALUE_8) continue;
    Instrument* instrument = &state->audioProject.instruments[track->note.instrument];

    FX targets[4];
    int values[4],operators[4];
    InstrumentMotionValue valueKinds[4];
    int targetCount = 0;
    for (int slot = 0; slot < 4; ++slot) {
      PlaybackModState* modulation = &track->note.modulation[slot];
      if (!modulation->modulation || !modulationIsLiveStick(modulation->modulation->type)) continue;
      FX fx;
      int base, range, fmOperator=0; InstrumentMotionValue value;
      if (!motionDestinationFX(state, trackIdx, instrument, track, modulation->modulation->destination, &fx, &base, &range, &value,&fmOperator)) continue;
      // The compact tracker command set records operator 1 only. Live
      // modulation keeps its fixed operator and full native parameter range.
      if (fx>=fxOAR && fx<=fxLEN &&
          (fmOperator>1 || !instrumentFXAvailableForInstrument(instrument,fx))) continue;
      int target = -1;
      for (int i = 0; i < targetCount; ++i) if (targets[i] == fx && operators[i]==fmOperator) target = i;
      int delta = playbackModScaleToRange(modulation->outValue, range);
      if (range == 16384) delta = delta / 129;
      if (target < 0) {
        target = targetCount++;
        targets[target] = fx;
        operators[target]=fmOperator;
        values[target] = base;
        valueKinds[target] = value;
      }
      values[target] += delta;
    }

    for (int target = 0; target < targetCount; ++target) {
      FX fx = targets[target];
      int fxValue = motionFXValue(values[target], valueKinds[target]);
      if (fx >= fxF11 && fx <= fxF28) {
        int a=fx-fxF11;
        fxValue=insertClamp(state->audioProject.trackInserts[trackIdx][a/8].module,a%8,values[target]);
      }
      if(fx>=fxFBR && fx<=fxLEN) {
        NativeFXInfo info{};
        if(instrumentNativeFXInfo(instrument,fx,&info,std::max(0,operators[target]-1)))fxValue=clampInt(fxValue,info.minimum,info.maximum);
      }
      if (mode == 1 && motionRecordLast[trackIdx][fx][operators[target]] == fxValue) continue;
      MotionRecordEvent event = {phrase, row, (FXId)fx, (uint8_t)fxValue, (uint8_t)(mode == 2)};
      if (!chipnomadMotionPushEvent(event)) {
        chipnomadMotionSetOverflow();
        continue;
      }
      motionRecordLast[trackIdx][fx][operators[target]] = (int16_t)fxValue;
    }
  }
}

static void captureVoiceMonitor(ChipNomadState* state, int owner,
                                const float* samples, int frames,
                                int channels, float envelope) {
  VoiceMonitor* monitor = &state->voiceMonitors[owner];
  for (int i = 0; i < VOICE_MONITOR_SAMPLES; ++i) {
    int frame = frames > 1 ? (i * (frames - 1)) / (VOICE_MONITOR_SAMPLES - 1) : 0;
    monitor->samples[i] = samples[frame * channels];
  }
  monitor->envelope = envelope;
  monitor->active = 1;
}

static int resizeMixBuffers(ChipNomadState* state, int requiredSize) {
  float* mixBuffer = (float*)malloc(requiredSize * sizeof(float));
  float* reverbBuffer = (float*)malloc(requiredSize * sizeof(float));
  float* delayBuffer = (float*)malloc(requiredSize * sizeof(float));
  float* insertBuffer = (float*)malloc((size_t)requiredSize * PROJECT_MAX_TRACKS * sizeof(float));
  float* audioInputTrackCurrent = (float*)calloc((size_t)requiredSize * PROJECT_MAX_TRACKS, sizeof(float));
  float* audioInputTrackPrevious = (float*)calloc((size_t)requiredSize * PROJECT_MAX_TRACKS, sizeof(float));
  float* sidechainBuffer = (float*)malloc((size_t)requiredSize * PROJECT_MAX_TRACKS * sizeof(float));
  if (!mixBuffer || !reverbBuffer || !delayBuffer || !insertBuffer || !audioInputTrackCurrent || !audioInputTrackPrevious || !sidechainBuffer) {
    free(sidechainBuffer);
    free(audioInputTrackPrevious);
    free(audioInputTrackCurrent);
    free(insertBuffer);
    free(mixBuffer);
    free(reverbBuffer);
    free(delayBuffer);
    return 0;
  }

  free(state->mixBuffer);
  free(state->reverbBuffer);
  free(state->delayBuffer);
  free(state->insertBuffer);
  free(state->audioInputTrackCurrent);
  free(state->audioInputTrackPrevious);
  free(state->sidechainBuffer);
  state->insertBuffer = insertBuffer;
  state->audioInputTrackCurrent = audioInputTrackCurrent;
  state->audioInputTrackPrevious = audioInputTrackPrevious;
  state->sidechainBuffer = sidechainBuffer;
  state->mixBuffer = mixBuffer;
  state->reverbBuffer = reverbBuffer;
  state->delayBuffer = delayBuffer;
  state->mixBufferSize = requiredSize;
  return 1;
}

static int instrumentFXCutoff(uint8_t value) {
  return (int)filterCutoffFromControl(value);
}

static float phraseGain(const PlaybackState* playback, const PlaybackTrackState* track,
                        const Instrument* instrument) {
  const float layer = track->note.layerGainActive ? track->note.volume1 / 255.0f : 1.0f;
  return instrument->volume * playbackVolumeGain(playback, track) / 255.0f * layer;
}

static int voiceOwnerTrack(int owner) {
  return owner < PROJECT_MAX_TRACKS ? owner : (owner - PROJECT_MAX_TRACKS) / INSTRUMENT_LAYER_COUNT;
}

static PlaybackTrackState* voiceOwnerState(ChipNomadState* state, int owner) {
  if (owner < PROJECT_MAX_TRACKS) return &state->playbackState.tracks[owner];
  int index = owner - PROJECT_MAX_TRACKS;
  return &state->playbackState.layerTracks[index / INSTRUMENT_LAYER_COUNT][index % INSTRUMENT_LAYER_COUNT];
}

static int voiceOwnerLimit(const ChipNomadState* state) {
  return state->voiceOwnerCount;
}

static bool voiceOwnerValid(const ChipNomadState* state, int owner) {
  return owner < PROJECT_MAX_TRACKS ? owner < state->audioProject.tracksCount
    : (state->layerVoiceTrackMask & (1u << voiceOwnerTrack(owner))) != 0;
}

static void updateVoiceOwnerCount(ChipNomadState* state) {
  state->voiceOwnerCount = state->audioProject.tracksCount;
  for (int track = state->audioProject.tracksCount - 1; track >= 0; --track)
    if (state->layerVoiceTrackMask & (1u << track)) {
      state->voiceOwnerCount = PROJECT_MAX_TRACKS + (track + 1) * INSTRUMENT_LAYER_COUNT;
      break;
    }
}

template <typename Voice>
static bool ownerVoicesActive(Voice* const pool[][CHORD_MAX_VOICES], int owner) {
  for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot)
    if (pool[owner][slot] && pool[owner][slot]->active()) return true;
  return false;
}

static void retireLayerTracks(ChipNomadState* state) {
  const uint8_t retiring = state->layerVoiceTrackMask & ~state->playbackState.layerTrackMask;
  if (!retiring) return;
  for (int track = 0; track < state->audioProject.tracksCount; ++track) {
    if (!(retiring & (1u << track))) continue;
    bool active = false;
    for (int lane = 0; lane < INSTRUMENT_LAYER_COUNT && !active; ++lane) {
      const int owner = PROJECT_MAX_TRACKS + track * INSTRUMENT_LAYER_COUNT + lane;
      active = ownerVoicesActive(state->sampleVoices, owner) ||
        ownerVoicesActive(state->soundbankVoices, owner) ||
        ownerVoicesActive(state->braidsVoices, owner) ||
        ownerVoicesActive(state->audioInputVoices, owner) ||
        ownerVoicesActive(state->scwfVoices, owner) ||
        ownerVoicesActive(state->plaitsVoices, owner) ||
        ownerVoicesActive(state->plaitsAltVoices, owner) ||
        ownerVoicesActive(state->achchidVoices, owner) ||
        ownerVoicesActive(state->drumSynthVoices, owner) ||
        ownerVoicesActive(state->mmeVoices, owner) ||
        ownerVoicesActive(state->monkVoices, owner) ||
        ownerVoicesActive(state->sinteredVoices, owner) ||
        ownerVoicesActive(state->bass808Voices, owner) ||
        ownerVoicesActive(state->opllVoices, owner) ||
        ownerVoicesActive(state->oplVoices, owner) ||
        ownerVoicesActive(state->fourOpVoices, owner) ||
        ownerVoicesActive(state->simpleChipVoices, owner) ||
        ownerVoicesActive(state->sidVoices, owner) ||
        (state->dx7Parts[owner] && state->dx7Parts[owner]->active());
    }
    if (!active) state->layerVoiceTrackMask &= ~(1u << track);
  }
  updateVoiceOwnerCount(state);
}

static int layerChildPan(ChipNomadState* state, int owner) {
  const PlaybackTrackState* lane = voiceOwnerState(state, owner);
  int child = 128;
  InstrumentType childType = InstrumentType::none;
  if (lane->note.instrument < PROJECT_MAX_INSTRUMENTS) {
    const Instrument& instrument = state->audioProject.instruments[lane->note.instrument];
    child = instrument.pan;
    childType = instrument.type;
  }
  for (const auto& mod : lane->note.modulation) {
    if (!mod.modulation || instrumentGenericModDestination(childType, mod.modulation->destination) != genericModInstrumentPan) continue;
    int value = playbackModScaleToRange(mod.outValue, 255);
    child = modulationIsAdditive(mod.modulation->type) || mod.modulation->type == ModulationType::SLFO ||
      mod.modulation->type == ModulationType::FLFO ? child + value : value;
  }
  return clampInt(child, 0, 255);
}

static bool processLayerVoiceEQ(ChipNomadState* state, int owner, int slot, float* stereo, int frames) {
  if (owner < PROJECT_MAX_TRACKS) return false;
  const PlaybackTrackState* lane = voiceOwnerState(state, owner);
  if (lane->note.instrument >= PROJECT_MAX_INSTRUMENTS) {
    state->layerEQActive[owner][slot] = 0;
    return false;
  }
  bool editing;
  auto* settings=state->audioCommands->instrumentFilter(state->audioProject,lane->note.instrument,editing);
  auto& filter=state->layerEQ[owner][slot];
  auto& active=state->layerEQActive[owner][slot];
  filter.update(settings,active,editing);
  if (!active && !filter.fading()) return false;
  filter.process(stereo,frames);
  return true;
}

static float effectiveTrackSend(ChipNomadState* state, int trackIdx,
                                bool reverb) {
  PlaybackTrackState* track = &state->playbackState.tracks[trackIdx];
  int value = reverb ? state->audioProject.trackReverbSend[trackIdx]
                     : state->audioProject.trackDelaySend[trackIdx];
  if (track->note.fx[reverb ? fxRSN : fxDSN].isOn)
    value = track->note.fx[reverb ? fxRSN : fxDSN].fxValue * 100 / 255;
  if (track->note.instrument != EMPTY_VALUE_8) {
    InstrumentType type = state->audioProject.instruments[track->note.instrument].type;
    for (int i = 0; i < 4; ++i) {
      PlaybackModState* mod = &track->note.modulation[i];
      if (!mod->modulation) continue;
      int destination = instrumentGenericModDestination(type,
        mod->modulation->destination);
      if (destination != (reverb ? genericModReverbSend : genericModDelaySend)) continue;
      int modulation = playbackModScaleToRange(mod->outValue, 100);
      value = (modulationIsAdditive(mod->modulation->type) ||
               mod->modulation->type == ModulationType::SLFO ||
               mod->modulation->type == ModulationType::FLFO)
        ? value + modulation : modulation;
    }
  }
  value = clampInt(value, 0, 100);
  return sendGain::mixer(value, state->audioProject.perceptualEffects);
}

static int effectivePan(ChipNomadState* state, int trackIdx, bool instrumentPan) {
  PlaybackTrackState* track = &state->playbackState.tracks[trackIdx];
  int value = instrumentPan ? 128 : state->audioProject.trackPan[trackIdx];
  InstrumentType type = InstrumentType::none;
  if (track->note.instrument != EMPTY_VALUE_8) {
    const Instrument* instrument = &state->audioProject.instruments[track->note.instrument];
    type = instrument->type;
    if (instrumentPan) value = instrument->pan;
  }
  FX fx = instrumentPan ? fxPAN : fxTPN;
  if (track->note.fx[fx].isOn) value = track->note.fx[fx].fxValue;
  if (instrumentPan && type == InstrumentType::SoundFont && track->note.fx[fxFPN].isOn)
    value = track->note.fx[fxFPN].fxValue;
  for (const auto& mod : track->note.modulation) {
    if (!mod.modulation) continue;
    int destination = instrumentGenericModDestination(type, mod.modulation->destination);
    if (destination != (instrumentPan ? genericModInstrumentPan : genericModTrackPan)) continue;
    int offset = playbackModScaleToRange(mod.outValue, 255);
    value = modulationIsAdditive(mod.modulation->type) || mod.modulation->type == ModulationType::SLFO || mod.modulation->type == ModulationType::FLFO ? value + offset : offset;
  }
  return clampInt(value, 0, 255);
}

static float panGain(int pan, int channel) {
  // Centre is deliberately transparent so old projects remain bit-identical.
  // Pan values are bytes; never call the costly software trig functions from
  // the per-sample audio path.
  static float gains[256][2];
  static bool initialized = false;
  if (!initialized) {
    for (int value = 0; value < 256; ++value) {
      gains[value][0] = value <= 128 ? 1.0f : cosf((value - 128) * 1.57079632679f / 127.0f);
      gains[value][1] = value >= 128 ? 1.0f : sinf(value * 1.57079632679f / 128.0f);
    }
    initialized = true;
  }
  return gains[clampInt(pan, 0, 255)][channel];
}

struct TrackPanMix {
  float leftGain = 1.0f, rightGain = 1.0f, amount = 0.0f, attenuation = 1.0f;
  int direction = 0;
  bool active = false;
};

static bool trackNeedsRender(const ChipNomadState* state, int track) {
  return state->playbackState.trackEnabled[track] || (state->audioModTrackMask & (1u << track));
}

static void updateAudioInputRoutedTracks(ChipNomadState* state) {
  uint8_t mask = 0, modulationMask = 0, waveMask = 0;
  memset(state->audioAmplitudeOwners, 0, sizeof(state->audioAmplitudeOwners));
  memset(state->audioCrossOwners, 0, sizeof(state->audioCrossOwners));
  for (int owner = 0; owner < voiceOwnerLimit(state); ++owner) {
    if (!voiceOwnerValid(state, owner)) continue;
    int instrumentIdx = voiceOwnerState(state, owner)->note.instrument;
    if (instrumentIdx >= PROJECT_MAX_INSTRUMENTS) continue;
    const Instrument& instrument = state->audioProject.instruments[instrumentIdx];
    if (instrument.type == InstrumentType::AudioIn && instrument.audioInputSource > InstrumentAudioInputSource::external &&
        (int)instrument.audioInputSource <= PROJECT_MAX_TRACKS)
      mask |= (uint8_t)(1u << ((int)instrument.audioInputSource - 1));
    for (const auto& mod : voiceOwnerState(state, owner)->note.modulation)
      if (mod.modulation && mod.modulation->type == ModulationType::Audio && mod.modulation->destination) {
        modulationMask |= (uint8_t)(1u << playbackModAudioSource(&mod));
        const auto mode = playbackModAudioMode(&mod);
        if (mode != AudioModulationMode::envelope) waveMask |= (uint8_t)(1u << playbackModAudioSource(&mod));
        if (mode == AudioModulationMode::amplitude || mode == AudioModulationMode::ring)
          state->audioAmplitudeOwners[owner] = 1;
        if (mode >= AudioModulationMode::diode)
          state->audioCrossOwners[owner] = 1;
      }
  }
  const uint8_t added = (mask | modulationMask) & ~(state->audioInputRoutedTrackMask | state->audioModTrackMask);
  const uint8_t routeAdded = mask & ~state->audioInputRoutedTrackMask;
  for (int track = 0; track < PROJECT_MAX_TRACKS; ++track)
    if (routeAdded & (1u << track))
      memset(state->audioInputRouteDelay[track], 0, sizeof(state->audioInputRouteDelay[track]));
  for (int track = 0; track < PROJECT_MAX_TRACKS; ++track)
    if (added & (1u << track)) {
      memset(state->audioInputTrackCurrent + (size_t)track * state->mixBufferSize, 0,
        (size_t)state->mixBufferSize * sizeof(float));
      memset(state->audioInputTrackPrevious + (size_t)track * state->mixBufferSize, 0,
        (size_t)state->mixBufferSize * sizeof(float));
    }
  state->audioInputRoutedTrackMask = mask;
  state->audioModTrackMask = modulationMask;
  const uint8_t waveAdded = waveMask & ~state->audioWaveTrackMask;
  for (int track = 0; track < PROJECT_MAX_TRACKS; ++track)
    if (waveAdded & (1u << track)) memset(state->audioWaveHistory[track], 0, sizeof(state->audioWaveHistory[track]));
  state->audioWaveTrackMask = waveMask;
}

static void prepareAudioWaveSamples(ChipNomadState* state, int frames) {
  for (int source = 0; source < PROJECT_MAX_TRACKS; ++source) {
    if (!(state->audioWaveTrackMask & (1u << source))) continue;
    for (int i = 0; i < frames; ++i)
      state->audioWaveSamples[source][i] = source < state->audioProject.tracksCount
        ? state->audioWaveHistory[source][(state->audioWavePosition + i) & 63] : 0.0f;
  }
}

static float audioAmplitudeGain(ChipNomadState* state, int owner, int frame) {
  if (!state->audioAmplitudeOwners[owner]) return 1.0f;
  float gain = 1.0f;
  for (const auto& mod : voiceOwnerState(state, owner)->note.modulation) {
    if (!mod.modulation || mod.modulation->type != ModulationType::Audio || !mod.modulation->destination) continue;
    const auto mode = playbackModAudioMode(&mod);
    const float sample = playbackModAudioSample(&mod, state->audioWaveSamples[playbackModAudioSource(&mod)][frame]);
    if (mode == AudioModulationMode::amplitude) gain *= 1.0f + sample;
    else if (mode == AudioModulationMode::ring) {
      const int amount = std::clamp(mod.modulation->amount + mod.amountOffset, -128, 127);
      const float depth = fabsf(amount / (amount < 0 ? 128.0f : 127.0f));
      gain *= 1.0f - depth + sample;
    }
  }
  return gain;
}

static TrackPanMix makeTrackPanMix(ChipNomadState* state, int instrumentPan, int trackPan) {
  TrackPanMix pan;
  if (state->benchmarkBypassPan || (instrumentPan == 128 && trackPan == 128)) return pan;
  pan.active = true;
  pan.leftGain = panGain(instrumentPan, 0);
  pan.rightGain = panGain(instrumentPan, 1);
  if (trackPan < 128) {
    pan.direction = -1;
    pan.amount = (128 - trackPan) / 128.0f;
  } else if (trackPan > 128) {
    pan.direction = 1;
    pan.amount = (trackPan - 128) / 127.0f;
  }
  pan.attenuation = 1.0f - pan.amount;
  return pan;
}

static TrackPanMix makeVoiceOwnerPanMix(ChipNomadState* state, int owner) {
  const int track = voiceOwnerTrack(owner);
  if (owner < PROJECT_MAX_TRACKS)
    return makeTrackPanMix(state, effectivePan(state, track, true), effectivePan(state, track, false));
  if (state->benchmarkBypassPan) return {};
  TrackPanMix pan = makeTrackPanMix(state, 128, effectivePan(state, track, false));
  pan.active = true;
  const int child = layerChildPan(state, owner);
  const int parent = effectivePan(state, track, true);
  pan.leftGain *= panGain(child, 0) * panGain(parent, 0);
  pan.rightGain *= panGain(child, 1) * panGain(parent, 1);
  return pan;
}

static inline void mixTrackFrame(ChipNomadState* state, int trackIdx,
                                 float left, float right, int frameIndex,
                                 const TrackPanMix& pan, int owner = -1) {
  if (owner < 0) owner = trackIdx;
  float amplitude = audioAmplitudeGain(state, trackIdx, frameIndex);
  if (owner != trackIdx) amplitude *= audioAmplitudeGain(state, owner, frameIndex);
  left *= amplitude;
  right *= amplitude;
  if (pan.active) {
    left *= pan.leftGain;
    right *= pan.rightGain;
    if (pan.direction < 0) {
      left += (right - left) * pan.amount * 0.5f;
      right *= pan.attenuation;
    } else if (pan.direction > 0) {
      right += (left - right) * pan.amount * 0.5f;
      left *= pan.attenuation;
    }
  }
  int sampleIndex = frameIndex * 2;
  const int target = state->audioCrossOwners[owner] ? owner : trackIdx;
  float* samples = state->audioCrossOwners[target] ? state->audioCrossBuffer[target]
    : state->insertBuffer + (size_t)trackIdx * state->mixBufferSize;
  state->trackMixMask |= 1u << trackIdx;
  samples[sampleIndex] += left;
  samples[sampleIndex + 1] += right;
}

static void processAudioCrossOwners(ChipNomadState* state, int frames) {
  // Children are processed before the parent's sum, once per owner, not per voice.
  for (int index = 0; index < voiceOwnerLimit(state); ++index) {
    const int owner = (index + PROJECT_MAX_TRACKS) % voiceOwnerLimit(state);
    if (!state->audioCrossOwners[owner] || !voiceOwnerValid(state, owner)) continue;
    auto& track = *voiceOwnerState(state, owner);
    float* buffer = state->audioCrossBuffer[owner];
    for (int m = 0; m < 4; ++m) {
      const auto& mod = track.note.modulation[m];
      auto& effect = state->audioCrossState[owner][m];
      if (!mod.modulation || mod.modulation->type != ModulationType::Audio ||
          !mod.modulation->destination || playbackModAudioMode(&mod) < AudioModulationMode::diode) {
        effect = {};
        if (state->audioVocoders[owner][m]) state->audioVocoders[owner][m]->reset();
        continue;
      }
      const auto mode = playbackModAudioMode(&mod);
      const uint8_t source = playbackModAudioSource(&mod);
      if (effect.mode != (uint8_t)mode || effect.source != source) {
        effect = {};
        effect.mode = (uint8_t)mode;
        effect.source = source;
        if (state->audioVocoders[owner][m]) state->audioVocoders[owner][m]->reset();
      }
      const int amount = std::clamp(mod.modulation->amount + mod.amountOffset, -128, 127);
      const float depth = std::fabs(amount / (amount < 0 ? 128.0f : 127.0f));
      const float sensitivity = std::clamp(mod.modulation->p4 + mod.p4Offset, 0, 255) / 64.0f;
      const float release = mode == AudioModulationMode::vocoder
        ? state->audioVocoders[owner][m]->releaseCoefficient(
          (uint8_t)std::clamp(mod.modulation->p3 + mod.p3Offset, 0, 255)) : 0.0f;
      for (int i = 0; i < frames; ++i) {
        const float input = state->audioWaveSamples[source][i] * sensitivity;
        const float sample = (mode == AudioModulationMode::vocoder ? input :
          std::clamp(input, -1.0f, 1.0f)) * (amount < 0 ? -1.0f : 1.0f);
        float wet[2] = {buffer[i * 2], buffer[i * 2 + 1]};
        if (mode == AudioModulationMode::vocoder) {
          assert(state->audioVocoders[owner][m] != nullptr);
          state->audioVocoders[owner][m]->process(sample, wet[0], wet[1], release);
        } else {
          wet[0] = trackAudioCrossSample(mode, wet[0], sample);
          wet[1] = trackAudioCrossSample(mode, wet[1], sample);
        }
        effect.depth += state->audioCrossSmoothing * (depth - effect.depth);
        for (int channel = 0; channel < 2; ++channel) {
          const float dc = wet[channel] - effect.input[channel] + state->audioCrossDC * effect.output[channel];
          effect.input[channel] = wet[channel];
          effect.output[channel] = dc;
          float& dry = buffer[i * 2 + channel];
          dry += effect.depth * (dc - dry);
        }
      }
    }
    const int physical = voiceOwnerTrack(owner);
    if (owner != physical && state->audioCrossOwners[physical]) {
      for (int i = 0; i < frames * 2; ++i) state->audioCrossBuffer[physical][i] += buffer[i];
      continue;
    }
    float* samples = state->insertBuffer + (size_t)physical * state->mixBufferSize;
    state->trackMixMask |= 1u << physical;
    for (int i = 0; i < frames * 2; ++i)
      samples[i] += buffer[i];
  }
}

static SoundChip* defaultChipFactory(int chipIndex, int sampleRate, ChipSetup setup) {
  setup.ay.stereoSeparation = 0;
  return new SoundChipAY(sampleRate, setup);
}

ChipNomadState* chipnomadCreate(void) {
  ChipNomadState* state = (ChipNomadState*)malloc(sizeof(ChipNomadState));
  if (!state) return NULL;

  memset(state, 0, sizeof(ChipNomadState));
  state->ownsProjectResources = 1;
  state->audioCommands = new AudioCommandQueue();
  state->midiRouter = midiRouterCreate();
  state->linkClient = linkClientCreate();
  fillFXNames();
  projectInit(&state->project);
  state->audioProject = state->project;
  playbackInit(&state->playbackState, &state->audioProject);
  updateVoiceOwnerCount(state);
  state->mixVolume = 1.0f;
  state->aySampleDithering = 1; // Default: ON
  state->braidsBits = 6;
  state->braidsSignatureSeed = 0x434354u;

  // Initialize mix buffer
  state->mixBufferSize = 8192;
  state->mixBuffer = (float*)malloc(state->mixBufferSize * sizeof(float));
  state->reverbBuffer = (float*)malloc(state->mixBufferSize * sizeof(float));
  state->delayBuffer = (float*)malloc(state->mixBufferSize * sizeof(float));
  state->insertBuffer = (float*)malloc((size_t)state->mixBufferSize * PROJECT_MAX_TRACKS * sizeof(float));
  state->audioInputTrackCurrent = (float*)calloc((size_t)state->mixBufferSize * PROJECT_MAX_TRACKS, sizeof(float));
  state->audioInputTrackPrevious = (float*)calloc((size_t)state->mixBufferSize * PROJECT_MAX_TRACKS, sizeof(float));
  state->sidechainBuffer = (float*)malloc((size_t)state->mixBufferSize * PROJECT_MAX_TRACKS * sizeof(float));
  if (!state->mixBuffer || !state->reverbBuffer || !state->delayBuffer || !state->insertBuffer || !state->audioInputTrackCurrent || !state->audioInputTrackPrevious || !state->sidechainBuffer) {
    free(state->sidechainBuffer);
    free(state->audioInputTrackPrevious);
    free(state->audioInputTrackCurrent);
    free(state->insertBuffer);
    free(state->mixBuffer);
    free(state->reverbBuffer);
    free(state->delayBuffer);
    free(state);
    return NULL;
  }

  state->audioMonitor = new AudioMonitor();
  state->masterEffects = new MasterEffects();

  state->monkPreview = new MonkSynthVoice();
  state->sidPreview = new SIDVoice();
  state->simpleChipPreview = new SimpleChipVoice();
  state->fourOpPreview = new FourOpVoice();
  state->oplPreview = new OPLVoice(); state->chipPreviewType = InstrumentType::none;
  state->dx7Preview = new DX7Part();
  state->opllPreview = new OPLLVoice();
  state->opllPreviewTrack = -1;
  return state;
}

void chipnomadDestroy(ChipNomadState* state) {
  if (!state) return;

  // Cleanup chips
  for (int i = 0; i < PROJECT_MAX_CHIPS; i++) {
    if (state->chips[i]) {
      delete state->chips[i];
      state->chips[i] = nullptr;
    }
  }
  for (auto*& chip : state->layerAYChips) {
    delete chip;
    chip = nullptr;
  }

  delete state->monkPreview;
  delete state->sidPreview;
  delete state->simpleChipPreview;
  delete state->fourOpPreview;
  delete state->oplPreview;
  delete state->dx7Preview;
  delete state->opllPreview;
  for (int i = 0; i < VOICE_OWNER_COUNT; i++) {
    for (int voice = 0; voice < CHORD_MAX_VOICES; ++voice) {
      delete state->braidsVoices[i][voice];
      delete state->soundbankVoices[i][voice];
      delete state->sampleVoices[i][voice];
      delete state->audioInputVoices[i][voice];
      delete state->scwfVoices[i][voice];
      delete state->plaitsVoices[i][voice];
      delete state->plaitsAltVoices[i][voice];
      delete state->achchidVoices[i][voice];
      delete state->drumSynthVoices[i][voice];
      delete state->monkVoices[i][voice];
      delete state->mmeVoices[i][voice];
      delete state->sidVoices[i][voice];
      delete state->simpleChipVoices[i][voice];
      delete state->fourOpVoices[i][voice];
      delete state->oplVoices[i][voice];
      if(!voice)delete state->dx7Parts[i];
      delete state->opllVoices[i][voice];
      delete state->sinteredVoices[i][voice];
      delete state->bass808Voices[i][voice];
    }
  }

  if (state->ownsProjectResources) projectFree(&state->project);

  for (auto* chain : state->insertChains) delete chain;
  delete state->masterInsertChain;
  free(state->insertBuffer);
  free(state->audioInputTrackCurrent);
  free(state->audioInputTrackPrevious);
  free(state->sidechainBuffer);
  // Cleanup mix buffer
  free(state->mixBuffer);
  free(state->reverbBuffer);
  free(state->delayBuffer);
  delete state->masterEffects;
  delete state->audioCommands;
  linkClientDestroy(state->linkClient);
  midiRouterDestroy(state->midiRouter);
  delete state->audioMonitor;

  free(state);
}

template <typename Voice>
static void syncVoicePool(Voice* (&pool)[VOICE_OWNER_COUNT][CHORD_MAX_VOICES], bool directNeeded, bool layerNeeded, float rate, int voiceTracks) {
  for (int owner = 0; owner < VOICE_OWNER_COUNT; ++owner) for (auto*& voice : pool[owner]) {
    const bool needed = owner < PROJECT_MAX_TRACKS ? directNeeded && owner < voiceTracks : layerNeeded;
    if (!needed) { delete voice; voice = nullptr; }
    else {
      if (!voice) voice = new Voice();
      voice->init(rate);
    }
  }
}

struct PreparedInstrumentVoices {
  InstrumentType type;
  void* voices[VOICE_OWNER_COUNT * CHORD_MAX_VOICES] = {};
  MonkSynthVoice* monkPreview = nullptr;
  void (*dispose)(PreparedInstrumentVoices*) = nullptr;
  ~PreparedInstrumentVoices() {
    if (dispose) dispose(this);
    delete monkPreview;
  }
};

template <typename Voice>
static void disposePreparedVoices(PreparedInstrumentVoices* prepared) {
  for (void* voice : prepared->voices) delete static_cast<Voice*>(voice);
}

template <typename Voice>
static void prepareVoices(PreparedInstrumentVoices* prepared, float rate) {
  prepared->dispose = disposePreparedVoices<Voice>;
  for (void*& slot : prepared->voices) {
    Voice* voice = new Voice();
    slot = voice;
    voice->init(rate);
  }
}

template <typename Voice>
static void prepareMissingVoices(PreparedInstrumentVoices* prepared,
                                 Voice* (&pool)[VOICE_OWNER_COUNT][CHORD_MAX_VOICES], float rate) {
  for (int owner = 0; owner < PROJECT_MAX_TRACKS; ++owner)
    for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) {
      if (pool[owner][slot]) continue;
      prepared->dispose = disposePreparedVoices<Voice>;
      Voice* voice = new Voice();
      prepared->voices[owner * CHORD_MAX_VOICES + slot] = voice;
      voice->init(rate);
    }
}

static InstrumentType voicePoolType(InstrumentType type) {
  switch (type) {
    case InstrumentType::DigiSophie: return InstrumentType::DrumSynth;
    case InstrumentType::VRC7: return InstrumentType::OPLL;
    case InstrumentType::OPL3: return InstrumentType::OPL2;
    case InstrumentType::GBPulse:
    case InstrumentType::GBNoise: return InstrumentType::SegaPSG;
    case InstrumentType::ArcadeFM: return InstrumentType::GenesisFM;
    default: return type;
  }
}

bool chipnomadCanSwitchInstrumentLive(InstrumentType type) {
  switch (voicePoolType(type)) {
    case InstrumentType::none:
    case InstrumentType::Braids: case InstrumentType::Plaits:
    case InstrumentType::PlaitsAlt: case InstrumentType::AChChid:
    case InstrumentType::DrumSynth: case InstrumentType::MME:
    case InstrumentType::Sintered: case InstrumentType::Monk: case InstrumentType::AudioIn:
    case InstrumentType::Bass808:
    case InstrumentType::OPLL: case InstrumentType::OPL2:
    case InstrumentType::SegaPSG: case InstrumentType::DX7:
    case InstrumentType::GenesisFM: case InstrumentType::SID:
    case InstrumentType::Layer:
      return true;
    default: return false;
  }
}

PreparedInstrumentVoices* chipnomadPrepareInstrumentVoices(ChipNomadState* state, InstrumentType type) {
  if (!state || state->sampleRate <= 0) return nullptr;
  type = voicePoolType(type);
  auto* prepared = new PreparedInstrumentVoices();
  prepared->type = type;
  const float rate = (float)state->sampleRate;
  switch (type) {
    case InstrumentType::Braids:
      prepareMissingVoices(prepared, state->braidsVoices, rate); break;
    case InstrumentType::Plaits:
      prepareMissingVoices(prepared, state->plaitsVoices, rate); break;
    case InstrumentType::PlaitsAlt:
      prepareMissingVoices(prepared, state->plaitsAltVoices, rate); break;
    case InstrumentType::AChChid:
      prepareMissingVoices(prepared, state->achchidVoices, rate); break;
    case InstrumentType::AudioIn:
      prepareMissingVoices(prepared, state->audioInputVoices, rate);
      break;
    case InstrumentType::DrumSynth:
      prepareMissingVoices(prepared, state->drumSynthVoices, rate); break;
    case InstrumentType::MME:
      prepareMissingVoices(prepared, state->mmeVoices, rate); break;
    case InstrumentType::Sintered:
      prepareMissingVoices(prepared, state->sinteredVoices, rate); break;
    case InstrumentType::Bass808:
      prepareMissingVoices(prepared, state->bass808Voices, rate); break;
    case InstrumentType::OPLL:
      prepareMissingVoices(prepared, state->opllVoices, rate); break;
    case InstrumentType::OPL2:
      prepareMissingVoices(prepared, state->oplVoices, rate); break;
    case InstrumentType::SegaPSG:
      prepareMissingVoices(prepared, state->simpleChipVoices, rate); break;
    case InstrumentType::GenesisFM:
      prepareMissingVoices(prepared, state->fourOpVoices, rate); break;
    case InstrumentType::SID:
      prepareMissingVoices(prepared, state->sidVoices, rate); break;
    case InstrumentType::DX7:
      prepared->dispose = disposePreparedVoices<DX7Part>;
      for (int track = 0; track < PROJECT_MAX_TRACKS; ++track) {
        if (!state->dx7Parts[track]) {
          auto* part = new DX7Part();
          prepared->voices[track] = part;
          part->init(rate);
        }
      }
      break;
    case InstrumentType::Monk:
      {
        bool missing = false, any = false;
        for (int owner = 0; owner < PROJECT_MAX_TRACKS; ++owner)
          for (auto* voice : state->monkVoices[owner]) { if (!voice) missing = true; else any = true; }
        if (!missing) break;
        if (!any) {
          prepared->monkPreview = new MonkSynthVoice();
          prepared->monkPreview->init(rate);
        }
        MonkSynthVoice* shared = any ? state->monkPreview : prepared->monkPreview;
        prepared->dispose = disposePreparedVoices<MonkSynthVoice>;
        for (int index = 0; index < PROJECT_MAX_TRACKS * CHORD_MAX_VOICES; ++index) {
          void*& slot = prepared->voices[index];
          if (state->monkVoices[index / CHORD_MAX_VOICES][index % CHORD_MAX_VOICES]) continue;
          auto* voice = new MonkSynthVoice();
          slot = voice;
          voice->init(rate, shared);
        }
      }
      break;
    default: break;
  }
  if (!prepared->dispose) { delete prepared; return nullptr; }
  return prepared;
}

template <typename Voice>
static void installVoices(Voice* (&pool)[VOICE_OWNER_COUNT][CHORD_MAX_VOICES],
                          PreparedInstrumentVoices* prepared) {
  for (int track = 0; track < VOICE_OWNER_COUNT; ++track)
    for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) {
      int index = track * CHORD_MAX_VOICES + slot;
      if (prepared->voices[index]) pool[track][slot] = static_cast<Voice*>(prepared->voices[index]);
      prepared->voices[index] = nullptr;
    }
}

void chipnomadInstallInstrumentVoices(ChipNomadState* state, PreparedInstrumentVoices* prepared) {
  if (!prepared) return;
  if (!state) { delete prepared; return; }
  switch (prepared->type) {
    case InstrumentType::Braids:
      installVoices(state->braidsVoices, prepared);
      chipnomadSetBraidsSettings(state, state->braidsBits, state->braidsDrift,
        state->braidsSignature, state->braidsSignatureSeed);
      break;
    case InstrumentType::Plaits: installVoices(state->plaitsVoices, prepared); break;
    case InstrumentType::PlaitsAlt: installVoices(state->plaitsAltVoices, prepared); break;
    case InstrumentType::AChChid: installVoices(state->achchidVoices, prepared); break;
    case InstrumentType::AudioIn: installVoices(state->audioInputVoices, prepared); break;
    case InstrumentType::DrumSynth: installVoices(state->drumSynthVoices, prepared); break;
    case InstrumentType::MME: installVoices(state->mmeVoices, prepared); break;
    case InstrumentType::Sintered: installVoices(state->sinteredVoices, prepared); break;
    case InstrumentType::Bass808: installVoices(state->bass808Voices, prepared); break;
    case InstrumentType::OPLL: installVoices(state->opllVoices, prepared); break;
    case InstrumentType::OPL2: installVoices(state->oplVoices, prepared); break;
    case InstrumentType::SegaPSG: installVoices(state->simpleChipVoices, prepared); break;
    case InstrumentType::GenesisFM: installVoices(state->fourOpVoices, prepared); break;
    case InstrumentType::SID: installVoices(state->sidVoices, prepared); break;
    case InstrumentType::Monk:
      if (prepared->monkPreview) {
        delete state->monkPreview;
        state->monkPreview = prepared->monkPreview;
        prepared->monkPreview = nullptr;
      }
      installVoices(state->monkVoices, prepared);
      break;
    case InstrumentType::DX7:
      for (int track = 0; track < VOICE_OWNER_COUNT; ++track) {
        if (prepared->voices[track]) state->dx7Parts[track] = static_cast<DX7Part*>(prepared->voices[track]);
        prepared->voices[track] = nullptr;
        for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot)
          state->dx7Voices[track][slot] = state->dx7Parts[track]
            ? &state->dx7Parts[track]->voices[slot] : nullptr;
      }
      break;
    default: break;
  }
  delete prepared;
}

void chipnomadInitChips(ChipNomadState* state, int sampleRate, ChipFactory factory, int voiceTracks) {
  if (!state) return;
  assert(voiceTracks > 0 && voiceTracks <= PROJECT_MAX_TRACKS);
  state->audioCommands->midiRecording.clear();
  for (auto& ramps : state->audioCommands->sends) ramps = {};
  state->stopTransition = {};
#if defined(ANDROID_BUILD) || defined(TEST)
  // A first sampler may rebuild its voice pool before the queued edit
  // reaches the callback. Audio is paused here, so use the same transition.
  AudioCommandQueue::joinNewSongTracks(state->playbackState,state->audioProject,state->project);
#endif
  state->audioCommands->sampleAge.reconcile(state->audioProject,state->project);
  state->audioCommands->evolve.memory.reconcile(state->audioProject,state->project,-1,state->playbackState);
  state->audioProject = state->project;
  EvolveMemory::planFills(state->audioProject,state->audioCommands->evolve.fills);
  state->playbackState.p = &state->audioProject;
  state->layerVoiceTrackMask = 0;
  updateVoiceOwnerCount(state);
  bool used[static_cast<int>(InstrumentType::totalCount)] = {};
  for (const auto& instrument : state->audioProject.instruments) {
    const int type = static_cast<int>(instrument.type);
    if (type < static_cast<int>(InstrumentType::totalCount)) used[type] = true;
  }
  auto has = [&](InstrumentType type) { return used[static_cast<int>(type)]; };
  bool layered[static_cast<int>(InstrumentType::totalCount)] = {};
  for (const auto& instrument : state->audioProject.instruments) {
    if (instrument.type != InstrumentType::Layer) continue;
    for (const auto& entry : instrument.chip.layer.entries)
      if (entry.instrument < PROJECT_MAX_INSTRUMENTS) {
        int type = (int)voicePoolType(state->audioProject.instruments[entry.instrument].type);
        if (type > 0 && type < (int)InstrumentType::totalCount) layered[type] = true;
      }
  }
  auto inLayer = [&](InstrumentType type) { return layered[(int)voicePoolType(type)]; };
  const bool hasMonk = has(InstrumentType::Monk) || inLayer(InstrumentType::Monk);

  // Cleanup existing chips if already initialized
  if (state->sampleRate > 0) {
    for (int i = 0; i < PROJECT_MAX_CHIPS; i++) {
      if (state->chips[i]) {
        delete state->chips[i];
        state->chips[i] = nullptr;
      }
    }
    for (auto*& chip : state->layerAYChips) {
      delete chip;
      chip = nullptr;
    }
  }

  // Zero the entire chips array for safety
  memset(state->chips, 0, sizeof(state->chips));
  memset(state->layerAYChips, 0, sizeof(state->layerAYChips));
  state->sampleRate = sampleRate;
  state->masterEffects->init((float)sampleRate);
  state->masterEQ.init((float)sampleRate);
  state->masterEQActive = 0;
  delete state->masterInsertChain;
  state->masterInsertChain = nullptr;
  for (auto*& chain : state->insertChains) {
    delete chain;
    chain = nullptr;
  }
  // Reinitialization can change the sample rate; reclaim all old DSP state
  // while audio is stopped before preparing instances at the new rate.
  state->audioCommands->discardProject();
  state->masterInsertChain = new(std::nothrow) InsertChain((float)sampleRate);
  if (state->masterInsertChain)
    state->masterInsertChain->sync(state->audioProject.masterInserts, &state->masterInsertAutomation);
  if (hasMonk) state->monkPreview->init((float)sampleRate);
  else state->monkPreview->unload();
  // Only reconfigure previews already used; first use initializes the others
  // on the producer thread while the host holds its audio lock.
  if (state->nativePreviewReady & 1) state->sidPreview->init((float)sampleRate);
  if (state->nativePreviewReady & 2) state->simpleChipPreview->init((float)sampleRate);
  if (state->nativePreviewReady & 4) state->fourOpPreview->init((float)sampleRate);
  if (state->nativePreviewReady & 8) state->oplPreview->init((float)sampleRate);
  if (state->nativePreviewReady & 16) state->dx7Preview->init((float)sampleRate);
  if (state->nativePreviewReady & 32) state->opllPreview->init((float)sampleRate);
  state->opllPreviewTrack = -1;
  const float rate = (float)sampleRate;
  state->audioCrossSmoothing = 1.0f - expf(-1.0f / (0.005f * rate));
  state->audioCrossDC = expf(-6.283185307f * 5.0f / rate);
  memset(state->audioCrossState, 0, sizeof(state->audioCrossState));
  syncVoicePool(state->braidsVoices, has(InstrumentType::Braids), inLayer(InstrumentType::Braids), rate, voiceTracks);
  if (state->braidsVoices[0][0]) chipnomadSetBraidsSettings(state, state->braidsBits,
    state->braidsDrift, state->braidsSignature, state->braidsSignatureSeed);
  syncVoicePool(state->soundbankVoices, has(InstrumentType::SoundFont), inLayer(InstrumentType::SoundFont), rate, voiceTracks);
  syncVoicePool(state->sampleVoices, has(InstrumentType::Sample), inLayer(InstrumentType::Sample), rate, voiceTracks);
  syncVoicePool(state->audioInputVoices, has(InstrumentType::AudioIn), inLayer(InstrumentType::AudioIn), rate, voiceTracks);
  syncVoicePool(state->scwfVoices, has(InstrumentType::SCWF) || has(InstrumentType::BYOWTBL), inLayer(InstrumentType::SCWF) || inLayer(InstrumentType::BYOWTBL), rate, voiceTracks);
  syncVoicePool(state->plaitsVoices, has(InstrumentType::Plaits), inLayer(InstrumentType::Plaits), rate, voiceTracks);
  syncVoicePool(state->plaitsAltVoices, has(InstrumentType::PlaitsAlt), inLayer(InstrumentType::PlaitsAlt), rate, voiceTracks);
  syncVoicePool(state->achchidVoices, has(InstrumentType::AChChid), inLayer(InstrumentType::AChChid), rate, voiceTracks);
  syncVoicePool(state->drumSynthVoices, has(InstrumentType::DrumSynth) || has(InstrumentType::DigiSophie),
    inLayer(InstrumentType::DrumSynth) || inLayer(InstrumentType::DigiSophie), rate, voiceTracks);
  syncVoicePool(state->mmeVoices, has(InstrumentType::MME), inLayer(InstrumentType::MME), rate, voiceTracks);
  syncVoicePool(state->sidVoices, has(InstrumentType::SID), inLayer(InstrumentType::SID), rate, voiceTracks);
  syncVoicePool(state->simpleChipVoices, has(InstrumentType::SegaPSG) || has(InstrumentType::GBPulse) || has(InstrumentType::GBNoise), inLayer(InstrumentType::SegaPSG), rate, voiceTracks);
  syncVoicePool(state->fourOpVoices, has(InstrumentType::GenesisFM) || has(InstrumentType::ArcadeFM), inLayer(InstrumentType::GenesisFM), rate, voiceTracks);
  syncVoicePool(state->oplVoices, has(InstrumentType::OPL2) || has(InstrumentType::OPL3), inLayer(InstrumentType::OPL2), rate, voiceTracks);
  syncVoicePool(state->opllVoices, has(InstrumentType::OPLL) || has(InstrumentType::VRC7), inLayer(InstrumentType::OPLL), rate, voiceTracks);
  syncVoicePool(state->sinteredVoices, has(InstrumentType::Sintered), inLayer(InstrumentType::Sintered), rate, voiceTracks);
  // The Bass808 handoff added the instrument type and its on-demand
  // ensureInstrumentVoices path, but never registered the pool here — any
  // FRESH state (offline exporter/bounce, chip reinit) had a NULL voice
  // pool, and applyVoiceEvents dereferenced it on the first note (segfault
  // when bouncing a Fatty project, or stressing parameters that force a
  // chip reinit).
  syncVoicePool(state->bass808Voices, has(InstrumentType::Bass808), inLayer(InstrumentType::Bass808), rate, voiceTracks);
  const bool directDX7 = has(InstrumentType::DX7), layerDX7 = inLayer(InstrumentType::DX7);
  for (int i = 0; i < VOICE_OWNER_COUNT; ++i) {
    const bool needed = i < PROJECT_MAX_TRACKS ? directDX7 && i < voiceTracks : layerDX7;
    if (!needed) { delete state->dx7Parts[i]; state->dx7Parts[i] = nullptr; }
    else {
      if (!state->dx7Parts[i]) state->dx7Parts[i] = new DX7Part();
      state->dx7Parts[i]->init(rate);
    }
    for (int voice = 0; voice < CHORD_MAX_VOICES; ++voice)
      state->dx7Voices[i][voice] = state->dx7Parts[i] ? &state->dx7Parts[i]->voices[voice] : nullptr;
    for (int voice = 0; voice < CHORD_MAX_VOICES; ++voice)
      state->layerEQ[i][voice].init(rate);
    memset(state->layerEQActive[i], 0, sizeof(state->layerEQActive[i]));
  }
  for (int i = 0; i < PROJECT_MAX_TRACKS; i++) {
    state->trackTilt[i].init((float)sampleRate);
    state->noteEQ[i].init((float)sampleRate);
    state->noteEQActive[i]=0;
    state->trackEQ[i].init((float)sampleRate);
    state->trackEQActive[i] = 0;
    state->insertChains[i] = new(std::nothrow) InsertChain((float)sampleRate);
    if (state->insertChains[i]) state->insertChains[i]->sync(state->audioProject.trackInserts[i], &state->playbackState.tracks[i].inserts);
    state->insertResetSeen[i] = state->playbackState.tracks[i].insertReset;
  }
  const bool directMonk = has(InstrumentType::Monk), layerMonk = inLayer(InstrumentType::Monk);
  for (int i = 0; i < VOICE_OWNER_COUNT; ++i)
    for (int voice = 0; voice < CHORD_MAX_VOICES; ++voice) {
      const bool needed = i < PROJECT_MAX_TRACKS ? directMonk : layerMonk;
      if (needed) {
        if (!state->monkVoices[i][voice]) state->monkVoices[i][voice] = new MonkSynthVoice();
        state->monkVoices[i][voice]->init(rate, state->monkPreview);
      } else { delete state->monkVoices[i][voice]; state->monkVoices[i][voice] = nullptr; }
    }

  state->audioCommands->initializeBeads(state);

  // Use provided factory or default
  ChipFactory chipFactory = factory ? factory : defaultChipFactory;

  // Initialize chips based on project's chipsCount
  for (int i = 0; i < state->audioProject.chipsCount; i++) {
    state->chips[i] = chipFactory(i, sampleRate, state->audioProject.chipSetup);
  }
  const bool layerAY = inLayer(InstrumentType::AY1) || inLayer(InstrumentType::AY2) ||
    inLayer(InstrumentType::AYSample);
  if (layerAY) {
    for (int owner = PROJECT_MAX_TRACKS; owner < VOICE_OWNER_COUNT; ++owner)
      state->layerAYChips[owner] = chipFactory((owner - PROJECT_MAX_TRACKS) / INSTRUMENT_LAYER_COUNT,
                                               sampleRate, state->audioProject.chipSetup);
  }
}

static int audioRateModulationFrames(const ChipNomadState* state) {
  int frames = 64;
  bool active = false;
  for (int trackIdx = 0; trackIdx < state->audioProject.tracksCount; ++trackIdx) {
    const PlaybackTrackState* tracks[1 + INSTRUMENT_LAYER_COUNT] = {
      &state->playbackState.tracks[trackIdx],
      &state->playbackState.layerTracks[trackIdx][0], &state->playbackState.layerTracks[trackIdx][1],
      &state->playbackState.layerTracks[trackIdx][2]};
    const int count = state->playbackState.layerTrackMask & (1u << trackIdx)
      ? 1 + INSTRUMENT_LAYER_COUNT : 1;
    for (int lane = 0; lane < count; ++lane) {
      const PlaybackTrackState* track = tracks[lane];
      for (int i = 0; i < 4; ++i) {
        const PlaybackModState* mod = &track->note.modulation[i];
        if (!mod->modulation ||
            (mod->modulation->type != ModulationType::FLFO && mod->modulation->type != ModulationType::Audio) ||
            mod->modulation->destination == 0) continue;
        active = true;
        if (mod->modulation->type == ModulationType::Audio &&
            playbackModAudioMode(mod) == AudioModulationMode::wave &&
            mod->modulation->amount + mod->amountOffset != 0 &&
            mod->modulation->p4 + mod->p4Offset > 0) {
          frames = std::min(frames, CCT_FLFO_MAX_CONTROL_FRAMES -
            state->audioWavePosition % CCT_FLFO_MAX_CONTROL_FRAMES);
        }
        if (mod->modulation->type == ModulationType::FLFO)
          frames = std::min(frames, std::min(CCT_FLFO_MAX_CONTROL_FRAMES,
            playbackModAudioControlFrames(mod, (float)state->sampleRate)));
      }
    }
  }
  return active ? frames : 0;
}

int chipnomadReserveRenderBuffers(ChipNomadState* state, int frames) {
  if (!state || frames <= 0 || frames > INT_MAX / 2) return 1;
  int requiredSize = frames * 2;
  if (!state->audioMonitor->reserve(frames)) return 1;
  if (!(requiredSize <= state->mixBufferSize || resizeMixBuffers(state, requiredSize))) return 1;
  return 0;
}

int chipnomadQueueTrackEnabled(ChipNomadState* state, const uint8_t enabled[PROJECT_MAX_TRACKS]) {
  return state && state->audioCommands && enabled ? state->audioCommands->pushTrackEnabled(enabled) : 0;
}

int chipnomadQueueProjectRefresh(ChipNomadState* state) {
  return chipnomadQueueEvolveApply(state,-1);
}

int chipnomadQueueEvolveApply(ChipNomadState* state,int appliedEvolve) {
  return state && state->audioCommands
    ? state->audioCommands->pushProject(state->project, state->sampleRate,
        (uint32_t)std::max(4096, state->mixBufferSize / 2),appliedEvolve)
    : 0;
}

void chipnomadQueueEQPreview(ChipNomadState* state,const EQPreview& edit) {
  if (!state || !state->audioCommands) return;
  auto& channel=state->audioCommands->eqEdits;
  channel.write()=edit;
  channel.send();
}

const float* chipnomadReadSpectrum(ChipNomadState* state) {
  if (!state || !state->audioCommands) return nullptr;
  const auto* block=state->audioCommands->spectrum.read();
  return block ? block->samples:nullptr;
}

void chipnomadInteractionPreview(ChipNomadState* state,int track,InteractionLink link,bool bypass,bool apply) {
  if (state && state->audioCommands) state->audioCommands->interaction.edit(track,link,bypass,apply);
}

int chipnomadQueueRhythmPreview(ChipNomadState* state,int index,const Phrase& phrase,
                                const GrooveSettings& groove) {
  return state && state->audioCommands && index>=0 && index<PROJECT_MAX_PHRASES
    ? state->audioCommands->pushRhythm(state->project,index,phrase,groove) : 0;
}

int chipnomadAuditionPhrase(ChipNomadState* state,int index,const Phrase& phrase,
                            const GrooveSettings* groove) {
  return state && state->audioCommands && index>=0 && index<PROJECT_MAX_PHRASES
    ? state->audioCommands->pushProject(state->project,state->sampleRate,
        (uint32_t)std::max(4096,state->mixBufferSize/2),index,&phrase,groove) : 0;
}

void chipnomadRequestClapStop(ChipNomadState* state) {
  if (state && state->audioCommands) state->audioCommands->requestClapStop();
}

void chipnomadResumeClap(ChipNomadState* state) {
  if (state && state->audioCommands) state->audioCommands->resumeClap();
}

void chipnomadStopClapAudio(ChipNomadState* state) {
  if (state && state->audioCommands) state->audioCommands->stopClapOnAudioThread();
}

void chipnomadServiceClapMainThread(ChipNomadState* state) {
  if (state && state->audioCommands) state->audioCommands->serviceClapMainThread();
}

int chipnomadQueuePlaybackScale(ChipNomadState* state, uint8_t root, ScalePreset preset) {
  return state && state->audioCommands ? state->audioCommands->pushScale(root, preset) : 0;
}

void chipnomadDiscardQueuedProject(ChipNomadState* state) {
  if (state && state->audioCommands) state->audioCommands->discardProject();
}

bool chipnomadAuditionReference(ChipNomadState* state,int track,bool phrase,int id,int transpose) {
  if (!state || !state->audioCommands || track<0 || track>=state->project.tracksCount ||
      track>=PROJECT_MAX_TRACKS || id<0 || id>=(phrase ? PROJECT_MAX_PHRASES:PROJECT_MAX_CHAINS) ||
      transpose< -128 || transpose>127) return false;
  auto& channel=state->audioCommands->auditions;
  channel.write()={track,id,transpose,phrase};
  channel.send();
  return true;
}

void chipnomadQueuePlaybackStop(ChipNomadState* state) {
  if (state && state->audioCommands) state->audioCommands->requestStop();
}

int chipnomadQueuePlaybackStartSong(ChipNomadState* state, int songRow, int chainRow, int loop) {
  return state && state->audioCommands ? state->audioCommands->pushCommand(0, songRow, chainRow, loop) : 0;
}
int chipnomadQueuePlaybackStartSongIfStopped(ChipNomadState* state, int songRow, int chainRow, int loop) {
  return state && state->audioCommands ? state->audioCommands->pushCommand(18, songRow, chainRow, loop) : 0;
}
int chipnomadQueuePlaybackStartSongAtTime(ChipNomadState* state, int songRow, int chainRow, int loop, uint64_t waitUntilMicros) {
  // Timed start (T40): playback begins once the audio thread observes
  // waitUntilMicros on its monotonic clock. waitUntilMicros == 0 fires
  // immediately (same as chipnomadQueuePlaybackStartSong).
  return state && state->audioCommands ? state->audioCommands->pushPendingStart(songRow, chainRow, loop, waitUntilMicros) : 0;
}
int chipnomadQueuePlaybackStartChain(ChipNomadState* state, int trackIdx, int songRow, int chainRow, int loop, uint64_t waitUntilMicros) {
  if (waitUntilMicros)
    return state && state->audioCommands ? state->audioCommands->pushPendingStart(songRow, chainRow, loop, waitUntilMicros, PlaybackMode::chain, trackIdx) : 0;
  return state && state->audioCommands ? state->audioCommands->pushCommand(1, trackIdx, songRow, chainRow, loop) : 0;
}
int chipnomadQueuePlaybackStartPhrase(ChipNomadState* state, int trackIdx, int songRow, int chainRow, int loop, uint64_t waitUntilMicros) {
  if (waitUntilMicros)
    return state && state->audioCommands ? state->audioCommands->pushPendingStart(songRow, chainRow, loop, waitUntilMicros, PlaybackMode::phrase, trackIdx) : 0;
  return state && state->audioCommands ? state->audioCommands->pushCommand(2, trackIdx, songRow, chainRow, loop) : 0;
}
bool chipnomadLiveFX(FXId command) {
  switch (command) {
    case fxRSN: case fxDSN:
    case fxPAN: case fxTPN: case fxVOL: case fxSVL:
    case fxSCF: case fxSRS: case fxSCF2: case fxSRS2:
    case fxSCF3: case fxSRS3: case fxSSP: case fxSPT: return true;
    default: return false;
  }
}

int chipnomadQueueLiveFX(ChipNomadState* state, int track, int song, int chain, int step, FXCell cell) {
  if (!state || !state->audioCommands || !chipnomadLiveFX(cell.command)) return 0;
  PhraseRow data{};
  data.fx[0] = cell;
  return state->audioCommands->pushCommand(21, track, song, chain, step, &data);
}

int chipnomadQueuePlaybackStartPhraseRow(ChipNomadState* state, int trackIdx, const PhraseRow* row) {
  return state && state->audioCommands && row ? state->audioCommands->pushCommand(3, trackIdx, 0, 0, 0, row) : 0;
}
// Full-sample one-shot preview of a LAZY sample: same as StartPhraseRow but
// sets the track's sliceBypass flag so the voice ignores slice mapping and
// the row's note pitch, playing the whole region at the sample's original
// pitch and speed.
int chipnomadQueuePlaybackStartPhraseRowFull(ChipNomadState* state, int trackIdx, const PhraseRow* row) {
  // kStartPhraseRowFull is appended after upstream's preview commands; the
  // numeric value must match the enum (raw IDs 14/15/16 are taken). The enum
  // is private, so the raw literal is used, matching upstream's own pushes.
  return state && state->audioCommands && row ? state->audioCommands->pushCommand(17, trackIdx, 0, 0, 0, row) : 0;
}
int chipnomadQueuePlaybackQueuePhrase(ChipNomadState* state, int trackIdx, int songRow, int chainRow) {
  return state && state->audioCommands ? state->audioCommands->pushCommand(4, trackIdx, songRow, chainRow) : 0;
}
int chipnomadQueuePlaybackStartLiveChain(ChipNomadState* state, int trackIdx, int songRow) {
  return state && state->audioCommands ? state->audioCommands->pushCommand(8, trackIdx, songRow) : 0;
}
int chipnomadQueuePlaybackQueueLiveChain(ChipNomadState* state, int trackIdx, int songRow, int urgent) {
  return state && state->audioCommands ? state->audioCommands->pushCommand(9, trackIdx, songRow, urgent) : 0;
}
int chipnomadQueuePlaybackQueueLiveScene(ChipNomadState* state, int songRow, int urgent) {
  if (!state || !state->audioCommands || songRow < 0 || songRow >= PROJECT_MAX_LENGTH ||
      state->project.viewMode != ViewMode::classic) return 0;
  for (int t = 0; t < state->project.tracksCount; ++t) {
    int c = state->project.song[songRow][t];
    if (c != EMPTY_VALUE_16 && (c >= PROJECT_MAX_CHAINS ||
        (state->project.chains[c].rows[0].phrase != EMPTY_VALUE_16 &&
         state->project.chains[c].rows[0].phrase >= PROJECT_MAX_PHRASES))) return 0;
  }
  return state->audioCommands->pushCommand(20, songRow, urgent);
}
int chipnomadQueuePlaybackPreviewNote(ChipNomadState* state, int trackIdx, uint8_t note, uint8_t instrument) {
  return state && state->audioCommands ? state->audioCommands->pushCommand(5, trackIdx, note, instrument) : 0;
}
int chipnomadQueueMidiInput(ChipNomadState* state, int track, uint8_t note, uint8_t instrument,
                            uint8_t velocity, uint64_t timestamp, int record, MidiRecordMode mode) {
  if (!state || !state->audioCommands || track < 0 || track >= state->project.tracksCount) return 0;
  return state->audioCommands->pushMidiInput(track, note, instrument, velocity, timestamp, record, mode);
}
int chipnomadConsumeMidiRecordEvent(ChipNomadState* state, MidiRecordEvent* event) {
  return state && state->audioCommands && event ? state->audioCommands->midiRecording.consume(event) : 0;
}
int chipnomadGetMidiRecordOverflow(ChipNomadState* state) {
  return state && state->audioCommands ? state->audioCommands->midiRecording.overflow() : 0;
}
int chipnomadQueuePlaybackStopPreview(ChipNomadState* state, int trackIdx) {
  return state && state->audioCommands ? state->audioCommands->pushCommand(6, trackIdx) : 0;
}
int chipnomadQueuePlaybackClearTrackFX(ChipNomadState* state, int trackIdx) {
  return state && state->audioCommands ? state->audioCommands->pushCommand(7, trackIdx) : 0;
}

void chipnomadQueueLoopRange(ChipNomadState* state, LoopRange range) {
  if (state && state->audioCommands) state->audioCommands->pushLoopRange(range);
}
void chipnomadQueueClearLoopRange(ChipNomadState* state) {
  if (state && state->audioCommands) state->audioCommands->clearLoopRange();
}
bool chipnomadCaptureAge(ChipNomadState* state,int index,SampleAgeFreeze& result) {
  if (!state || !state->audioCommands || unsigned(index)>=PROJECT_MAX_INSTRUMENTS) return false;
  const auto& from=state->audioProject.instruments[index];
  const auto& to=state->project.instruments[index];
  if (from.type!=InstrumentType::Sample || to.type!=InstrumentType::Sample ||
      from.chip.sample.data!=to.chip.sample.data || !to.chip.sample.data ||
      from.ageFreeze.reset!=to.ageFreeze.reset || !to.chip.sample.age.amount) return false;
  const auto layout=SampleAgeFreeze::identify(to.chip.sample);
  if (SampleAgeFreeze::identify(from.chip.sample)!=layout) return false;
  result={};
  if (!state->audioCommands->sampleAge.capture(index,result,&to.chip.sample.age)) return false;
  result.layout=layout;
  result.reset=to.ageFreeze.reset;
  return true;
}

const PlaybackStatus* chipnomadGetPlaybackStatus(ChipNomadState* state) {
  if (!state) return NULL;
  state->audioCommands->collectBeads();
  state->audioCommands->readStatus(&state->uiPlaybackStatus);
  return &state->uiPlaybackStatus;
}
int chipnomadGetCommandOverflow(ChipNomadState* state) {
  return state && state->audioCommands ? state->audioCommands->commandOverflow() : 0;
}
int chipnomadGetRenderBufferOverflow(ChipNomadState* state) {
  return state && state->audioCommands ? state->audioCommands->renderBufferOverflow() : 0;
}
void chipnomadSetRenderBufferOverflow(ChipNomadState* state) {
  if (state && state->audioCommands) state->audioCommands->setRenderBufferOverflow();
}

static void applyVoicePostModulations(const PlaybackTrackState* track, InstrumentType type,
                                      int* attack, int* decay, int* sustain, int* release,
                                      int* shape, int* triggerDecay, int* triggerColor) {
  int* values[] = {attack, decay, sustain, release, shape, triggerDecay, triggerColor};
  for (int i = 0; i < 4; ++i) {
    const PlaybackModState* mod = &track->note.modulation[i];
    if (!mod->modulation) continue;
    int destination = instrumentGenericModDestination(type, mod->modulation->destination);
    if (destination < genericModEnvelopeAttack || destination >= genericModFirstP5) continue;
    int index = destination - genericModEnvelopeAttack;
    int value = playbackModScaleToRange(mod->outValue, 255);
    *values[index] = modulationIsAdditive(mod->modulation->type) ? *values[index] + value : value;
  }
  for (int i = 0; i < 7; ++i) *values[i] = clampInt(*values[i], 0, 255);
}

static void updateAudioRateModulations(ChipNomadState* state, int frames) {
  bool allVoices = false;
  bool types[(int)InstrumentType::totalCount] = {};
  const auto markType = [&](const PlaybackTrackState* track) {
    if (track->note.instrument >= PROJECT_MAX_INSTRUMENTS) return;
    const auto type = state->audioProject.instruments[track->note.instrument].type;
    if (type < InstrumentType::totalCount) types[(int)type] = true;
  };
  float peaks[PROJECT_MAX_TRACKS] = {};
  for (int source = 0; source < state->audioProject.tracksCount; ++source) {
    if (!(state->audioModTrackMask & (1u << source))) continue;
    const float* samples = state->audioInputTrackPrevious + (size_t)source * state->mixBufferSize;
    for (int i = 0; i < state->audioInputTrackPreviousFrames * 2; ++i)
      peaks[source] = std::max(peaks[source], fabsf(samples[i]));
  }
  for (int trackIdx = 0; trackIdx < state->audioProject.tracksCount; ++trackIdx) {
    PlaybackTrackState* tracks[1 + INSTRUMENT_LAYER_COUNT] = {
      &state->playbackState.tracks[trackIdx],
      &state->playbackState.layerTracks[trackIdx][0], &state->playbackState.layerTracks[trackIdx][1],
      &state->playbackState.layerTracks[trackIdx][2]};
    const int count = state->playbackState.layerTrackMask & (1u << trackIdx)
      ? 1 + INSTRUMENT_LAYER_COUNT : 1;
    for (int lane = 0; lane < count; ++lane) {
      PlaybackTrackState* track = tracks[lane];
      bool audioActive = false;
      for (auto& mod : track->note.modulation) {
        if (mod.modulation && mod.modulation->type == ModulationType::Audio) {
          const auto mode = playbackModAudioMode(&mod);
          if (mode == AudioModulationMode::envelope) {
            playbackModNextAudioEnvelope(&mod, (float)state->sampleRate, frames, peaks[playbackModAudioSource(&mod)]);
          } else if (mode == AudioModulationMode::wave) {
            // Align control updates to sample position, not callback boundaries.
            if (state->audioWavePosition % CCT_FLFO_MAX_CONTROL_FRAMES == 0)
              mod.outValue = (int16_t)(playbackModAudioSample(&mod, state->audioWaveSamples[playbackModAudioSource(&mod)][0]) * 32385.0f);
          } else mod.outValue = 0;
          audioActive |= mod.modulation->destination != 0 &&
            (mode == AudioModulationMode::envelope || mode == AudioModulationMode::wave);
        } else {
          playbackModNextAudioFrames(&mod, (float)state->sampleRate, frames);
          allVoices |= mod.modulation && mod.modulation->type == ModulationType::FLFO &&
            mod.modulation->destination != 0;
        }
      }
      if (audioActive) {
        markType(track);
        if (lane == 0)
          for (int child = 1; child < count; ++child) markType(tracks[child]);
      }
    }
  }
  const auto needs = [&](InstrumentType type) { return allVoices || types[(int)type]; };
  if (needs(InstrumentType::SoundFont)) updateSoundbankVoices(state);
  if (needs(InstrumentType::Sample)) updateSampleVoices(state);
  if (needs(InstrumentType::AudioIn)) updateAudioInputVoices(state);
  if (needs(InstrumentType::SCWF) || needs(InstrumentType::BYOWTBL)) updateSCWFVoices(state);
  if (needs(InstrumentType::Braids)) updateBraidsVoices(state);
  if (needs(InstrumentType::Plaits)) updatePlaitsVoices(state);
  if (needs(InstrumentType::PlaitsAlt)) updatePlaitsAltVoices(state);
  if (needs(InstrumentType::AChChid)) updateAChChidVoices(state);
  if (needs(InstrumentType::DrumSynth) || needs(InstrumentType::DigiSophie)) updateDrumSynthVoices(state);
  if (needs(InstrumentType::MME)) updateMMEVoices(state);
  if (needs(InstrumentType::Monk)) updateMonkVoices(state);
  if (needs(InstrumentType::Sintered)) updateSinteredVoices(state);
  if (needs(InstrumentType::OPLL) || needs(InstrumentType::VRC7)) updateOPLLVoices(state);
  if (needs(InstrumentType::OPL2) || needs(InstrumentType::OPL3)) updateOPLVoices(state);
  if (needs(InstrumentType::SegaPSG) || needs(InstrumentType::GBPulse) || needs(InstrumentType::GBNoise))
    updateSimpleChipVoices(state);
  if (needs(InstrumentType::GenesisFM) || needs(InstrumentType::ArcadeFM)) updateFourOpVoices(state);
  if (needs(InstrumentType::SID)) updateSIDVoices(state);
  if (needs(InstrumentType::DX7)) updateDX7Voices(state);
  updateInsertValues(state);
}

static void updateInstrumentVoices(ChipNomadState* state, uint64_t dueMicros, bool transportTick=false) {
  updateSoundbankVoices(state);
  updateSampleVoices(state,-1,transportTick); updateAudioInputVoices(state); updateSCWFVoices(state); updateBraidsVoices(state);
  updatePlaitsVoices(state); updatePlaitsAltVoices(state); updateAChChidVoices(state); updateDrumSynthVoices(state);
  updateMMEVoices(state); updateMonkVoices(state); updateSinteredVoices(state); updateBass808Voices(state);
  updateOPLLVoices(state); updateOPLVoices(state); updateFourOpVoices(state); updateSimpleChipVoices(state);
  updateSIDVoices(state); updateDX7Voices(state); applyVoiceEvents(state, dueMicros);
}

static void resetPlaybackAudio(ChipNomadState* state) {
  for (auto& ramps : state->audioCommands->sends) ramps = {};
  state->masterEffects->reset();
  memset(state->audioWaveHistory, 0, sizeof(state->audioWaveHistory));
  state->audioWavePosition = 0;
  memset(state->audioCrossState, 0, sizeof(state->audioCrossState));
  for (auto& owner : state->audioVocoders)
    for (auto* vocoder : owner) if (vocoder) vocoder->reset();
}

static void stopStandalonePreview(ChipNomadState* state) {
  state->monkPreview->kill();state->sidPreview->kill();state->fourOpPreview->kill();state->dx7Preview->kill();state->opllPreview->kill(); state->oplPreview->kill();state->simpleChipPreview->kill(); state->opllPreviewTrack = -1;
}

PhrasePrint* chipnomadPhrasePrint(ChipNomadState* state) {
  return state && state->audioCommands ? &state->audioCommands->evolve.print:nullptr;
}

int playbackEvolveFrames(ChipNomadState* state,int track,int phrase,int source,int lookahead,float* exactMs) {
  auto* commands=state->audioCommands;
  if (!commands || commands->listening.track>=0) return 0;
  float ms=commands->evolve.timingMs(*state->playbackState.p,track,phrase,source,lookahead);
  if (exactMs) *exactMs=ms;
  return int(std::lround(ms*state->sampleRate/1000.));
}

bool playbackFill(ChipNomadState* state,int t,int id,int source,int lookahead,PhraseRow& result,
                  int song,int chain) {
  if (!state || !state->audioCommands || state->audioCommands->listening.track>=0 ||
      unsigned(id)>=PROJECT_MAX_PHRASES) return false;
  const auto& playback=state->playbackState;
  auto& p=*playback.p;
  const auto& ph=p.phrases[id];
  if (!ph.evolve.filling() || ph.evolve.bypass || unsigned(t)>=PROJECT_MAX_TRACKS) return false;
  auto& memory=state->audioCommands->evolve;
  const auto& plan=memory.fills[id];
  const uint32_t ticks=memory.atAttack(t,id,lookahead);
  if (!ph.evolve.fill.scaleRange) return plan.resolve(ph,ph.evolve,source,ticks,result);
  if (unsigned(source)>=PHRASE_STEPS || !plan.rank[source]) return false;
  const auto& track=playback.tracks[t];
  if (song<0) { song=track.songRow; chain=track.chainRow; }
  const int shift=track.mode==PlaybackMode::phraseRow ? 0:int8_t(playbackResolveTransposeAt(&p,song,t,chain));
  auto& scale=memory.scaleFor(p,playback,t,id,shift);
  return scale.resolve(ph,ph.evolve,plan,source,ticks,result);
}

bool playbackEvolveRest(ChipNomadState* state,int track,int phrase,int source,int lookahead) {
  auto* commands=state->audioCommands;
  return commands && commands->listening.track<0 &&
    commands->evolve.rest(*state->playbackState.p,track,phrase,source,lookahead);
}

static int advancePlaybackFrame(ChipNomadState* state, uint64_t dueMicros) {
  const int wasPlaying = playbackIsPlaying(&state->playbackState);
  const int transportWasPlaying = playbackTransportIsPlaying(&state->playbackState);
  state->audioCommands->applyEQ();
  state->audioCommands->applyProject(state);
  state->audioCommands->applyRhythm(state);
  state->playbackState.p = &state->audioProject;
  // Timed playback start: a queued start-at-time fires on the first
  // tick frame at or after its target host time. Uses the frame's
  // dueMicros (the wall-clock time of this tick's first sample) rather
  // than a second now() call, so the start lands within one tick frame
  // of the requested time and stays consistent with MIDI event
  // scheduling. A stop request cancels a held start (stop wins).
  if (state->audioCommands->takeStopRequest()) {
    state->audioCommands->auditions.read();
    state->audioCommands->listening={};
    state->audioCommands->cancelPendingStart();
    chipnomadMidiPanic(state);
    playbackStop(&state->playbackState);
    state->audioCommands->sampleAge.begin();
    state->audioCommands->interaction.reset();
    state->audioCommands->evolve.begin();
    state->monkPreview->kill();state->sidPreview->kill();state->fourOpPreview->kill();state->dx7Preview->kill();state->opllPreview->kill(); state->oplPreview->kill();state->simpleChipPreview->kill(); state->opllPreviewTrack = -1;
  }
  state->audioCommands->servicePendingStart(&state->playbackState, dueMicros);
  for (int t = 0; t < PROJECT_MAX_TRACKS; ++t) {
    if (!state->insertChains[t]) continue;
    auto& track = state->playbackState.tracks[t];
    state->insertChains[t]->setTempo(state->audioProject.tickRate);
    uint16_t cleared = state->insertChains[t]->sync(state->audioProject.trackInserts[t], &track.inserts,
        t < state->audioProject.tracksCount && trackNeedsRender(state, t));
    for (int address = 0; address < 16; ++address) if (cleared & (1u << address)) {
      track.slewTarget[fxF11 + address] = -1;
      track.slewRemaining[fxF11 + address] = 0;
    }
  }
  if (state->masterInsertChain)
    state->masterInsertChain->setTempo(state->audioProject.tickRate);
  if (state->masterInsertChain)
    state->masterInsertChain->sync(state->audioProject.masterInserts, &state->masterInsertAutomation);
  const bool trackMaskChanged = state->audioCommands->applySettings(&state->playbackState);
  state->audioCommands->applyCommands(state);
  state->audioCommands->beginAuditionTick(state);
  state->audioCommands->applyMidiCommands(state);
  updateAudioInputRoutedTracks(state);
  if (!wasPlaying && playbackIsPlaying(&state->playbackState)) resetPlaybackAudio(state);
  for (int t = 0; t < PROJECT_MAX_TRACKS; ++t) {
    auto& track = state->playbackState.tracks[t];
    if (track.insertReset != state->insertResetSeen[t]) {
      if (state->insertChains[t])
        state->insertChains[t]->reset(wasPlaying && !playbackIsPlaying(&state->playbackState));
      state->insertResetSeen[t] = track.insertReset;
    }
  }
  float axes[4];
  for (int i = 0; i < 4; ++i) axes[i] = chipnomadLiveStickAxis(i);
  int enabled = chipnomadLiveStickIsEnabled();
  if (!enabled && chipnomadMotionRateResetPending()) enabled = 1;
  playbackUpdateLiveStickModulation(&state->playbackState, axes, enabled);
  state->frameSampleCounter += state->sampleRate / state->audioProject.tickRate;
  uint8_t activeTracks = 0;
  for (int t = 0; t < state->audioProject.tracksCount; ++t) {
    if (state->playbackState.tracks[t].mode != PlaybackMode::stopped)
      activeTracks |= 1u << t;
  }
  // Snapshot the editor once. Activity must decide before the target
  // changes instrument, EQ, sends, Age or a currently sounding voice.
  auto& interaction=state->audioCommands->interaction;
  if (!transportWasPlaying) interaction.reset();
  const auto targets=interaction.begin(state->audioProject,int(state->frameSampleCounter));
  state->playbackState.activityTargets=state->audioCommands->listening.track<0 ? targets:0;
  auto& print=state->audioCommands->evolve.print;
  print.before(state->playbackState,transportWasPlaying);
  int allTracksStopped = playbackNextFrame(state);
  state->playbackState.activityTargets=0;
  state->audioCommands->endAuditionTick(state);
  midiRouterAdvanceNotes(state->midiRouter, dueMicros);
  // Stopping a track can reset it before voice events release MIDI notes.
  for (int t = 0; t < state->audioProject.tracksCount; ++t) {
    if (!(activeTracks & (1u << t)) || state->playbackState.tracks[t].mode != PlaybackMode::stopped) continue;
    midiRouterReleaseOwner(state->midiRouter, t, dueMicros);
    for (int lane = 0; lane < INSTRUMENT_LAYER_COUNT; ++lane)
      midiRouterReleaseOwner(state->midiRouter, PROJECT_MAX_TRACKS + t * INSTRUMENT_LAYER_COUNT + lane, dueMicros);
  }
  state->audioCommands->recordMidiTick(state->playbackState, dueMicros);
  state->layerVoiceTrackMask |= state->playbackState.layerTrackMask;
  updateVoiceOwnerCount(state);
  if (!wasPlaying && playbackIsPlaying(&state->playbackState) && state->masterInsertChain)
    state->masterInsertChain->reset();
  for (int t = 0; t < state->audioProject.tracksCount; ++t)
    if (state->playbackState.tracks[t].note.noteTriggered) {
      state->audioCommands->sends[t] = {};
      if (state->insertChains[t]) state->insertChains[t]->trigger();
    }
  const int isPlaying = playbackIsPlaying(&state->playbackState);
  // Auditioning a note/row is not a transport start for external gear.
  const int transportPlaying = playbackTransportIsPlaying(&state->playbackState);
  // A natural song end has no Stop command. Clear the clock before the
  // next launch reads its first row and consults Activity in playbackNextFrame.
  if (transportWasPlaying && !transportPlaying) state->audioCommands->evolve.begin();
  if (transportWasPlaying && !transportPlaying) interaction.reset();
  midiRouterMasterTick(state->midiRouter, transportPlaying, dueMicros);
  // Mute/solo changes gate the mix in either direction. Correct their output
  // boundary just like a stop, without altering voice or transport state.
  // Repeated settings and changes to unused tracks leave normal audio alone.
  if ((wasPlaying && !isPlaying && !state->playbackState.stopRange.enabled) ||
      (trackMaskChanged && (isPlaying || state->opllPreviewTrack >= 0)))
    state->stopTransition.begin(state->sampleRate);
  if (!transportPlaying || !transportWasPlaying) state->linkPhaseTicks = 0;
  else state->linkPhaseTicks++;
  motionRecordFrame(state);
  if (allTracksStopped) playbackUpdateLiveStickModulation(&state->playbackState, axes, enabled);
  // Only engines that report live controls may keep a bar moving. A track
  // can retain its instrument number when that instrument changes type.
  for (int t = 0; t < state->audioProject.tracksCount; ++t)
    state->playbackState.tracks[t].liveInstrument = EMPTY_VALUE_8;
  const bool advanceAge=transportPlaying && state->audioCommands->listening.track<0;
  if (advanceAge) {
    if (!transportWasPlaying) state->audioCommands->sampleAge.begin();
    else state->audioCommands->sampleAge.advance();
    if (!transportWasPlaying) state->audioCommands->evolve.begin();
    state->audioCommands->evolve.tick(state->audioProject,state->playbackState);
  }
  updateInstrumentVoices(state, dueMicros,advanceAge);
  print.after(state->playbackState,advanceAge);
  // Publish wear after this tick's attacks, even when the next tick is silent.
  if (advanceAge) state->audioCommands->sampleAge.updateReadings(state->audioProject);
  retireLayerTracks(state);
  for (int t = 0; t < state->audioProject.tracksCount; ++t) {
    PlaybackTrackState& track = state->playbackState.tracks[t];
    if (track.note.instrument < PROJECT_MAX_INSTRUMENTS &&
        state->audioProject.instruments[track.note.instrument].type == InstrumentType::Layer)
      track.liveInstrument = track.note.instrument;
  }
  if (state->audioOverload > 0) state->audioOverload--;
  for (int i = 0; i < PROJECT_MAX_TRACKS; ++i)
    if (state->trackClipping[i] > 0) state->trackClipping[i]--;
  updateInsertValues(state);
  detectAYPitchConflicts(state);
  state->audioCommands->publishStatus(&state->playbackState, state->linkPhaseTicks, dueMicros);
  if (playbackIsPlaying(&state->playbackState) && state->opllPreviewTrack >= 0)
    stopStandalonePreview(state);
  bool insertTail = state->masterInsertChain && state->masterInsertChain->tailActive();
  for (int t = 0; t < state->audioProject.tracksCount; ++t)
    if (trackNeedsRender(state, t) && state->insertChains[t] && state->insertChains[t]->tailActive())
      insertTail = true;
  return allTracksStopped && state->opllPreviewTrack < 0 &&
    !state->masterEffects->tailActive() && !insertTail;
}

static void activeEffectBuses(ChipNomadState* state, bool* reverb, bool* delay) {
  *reverb = state->masterEffects->reverbTailActive();
  *delay = state->masterEffects->delayTailActive();
  for (int i = 0; i < state->audioProject.tracksCount; ++i) {
    auto& ramps = state->audioCommands->sends[i];
    if (!state->playbackState.trackEnabled[i])
      ramps = {};
    *reverb |= ramps.reverb.remaining || effectiveTrackSend(state, i, true) > 0.0f;
    *delay |= ramps.delay.remaining || effectiveTrackSend(state, i, false) > 0.0f;
  }
  *reverb |= *delay && state->audioProject.delayReverbSend > 0;
}

static int prepareRenderChunk(ChipNomadState* state, float* output, int frames,
                              bool* hasReverb, bool* hasDelay) {
  state->trackMixMask = 0;
  for (int i = 0; i < VOICE_OWNER_COUNT; ++i) state->voiceMonitors[i].active = 0;
  int requiredSize = frames * 2;
  if (requiredSize > state->mixBufferSize) {
    state->audioCommands->setRenderBufferOverflow();
    return 0;
  }
  for (int t = 0; t < state->audioProject.tracksCount; ++t)
    if ((state->audioInputRoutedTrackMask | state->audioModTrackMask) & (1u << t))
      memset(state->audioInputTrackCurrent + (size_t)t * state->mixBufferSize, 0,
        (size_t)requiredSize * sizeof(float));
  state->sidechainSourceMask = 0;
  state->spatialSidechainSourceMask = 0;
  state->masterSidechainExcludeMask = 0;
  for (int t = 0; t < state->audioProject.tracksCount; ++t)
    for (int slot = 0; slot < 2; ++slot) {
      const auto& c = state->audioProject.trackInserts[t][slot];
      const int parameter = insertDuckSourceParameter(c.module);
      if (parameter >= 0) {
        const int source = state->insertValues[t][slot][parameter] -
          (c.module == insertCompressor ? 3 : 1);
        if (source >= 0 && source < state->audioProject.tracksCount) {
          state->sidechainSourceMask |= 1u << source;
          if (insertSpatialModule(c.module)) state->spatialSidechainSourceMask |= 1u << source;
        }
      }
    }
  for (int slot = 0; slot < 2; ++slot) {
    const auto& c = state->audioProject.masterInserts[slot];
    const int parameter = insertDuckSourceParameter(c.module);
    if (parameter < 0) continue;
    const int source = c.values[parameter] - (c.module == insertCompressor ? 3 : 1);
    if (source < 0 || source >= state->audioProject.tracksCount) continue;
    state->sidechainSourceMask |= 1u << source;
    if (insertSpatialModule(c.module)) state->spatialSidechainSourceMask |= 1u << source;
    if (c.module == insertCompressor && !c.bypass && c.values[7])
      state->masterSidechainExcludeMask |= 1u << source;
  }
  for (int t = 0; t < state->audioProject.tracksCount; ++t)
    if (!state->insertChains[t]) {
      state->sidechainSourceMask &= ~(1u << t);
      state->masterSidechainExcludeMask &= ~(1u << t);
    }
  for (int t = 0; t < PROJECT_MAX_TRACKS; ++t) {
    const uint8_t instrument = state->playbackState.tracks[t].note.instrument;
    const auto& track=state->playbackState.tracks[t];
    const auto& note=track.soundingEQ;
    const auto& edit=state->audioCommands->edit;
    const bool target=edit.scope==EQPreview::note && track.liveStep>=0 &&
      edit.steps.has(track.liveStep) &&
      soundingPhrase(state->audioProject,track,t)==edit.target;
    InstrumentEQ settings;
    const InstrumentEQ* step=nullptr;
    if (target && !edit.bypassOnly) step=edit.bypass ? nullptr:&edit.eq;
    else if (!(target ? edit.bypass:note.bypass) && (note.gain[0] || note.gain[1] || note.gain[2])) {
      instrumentEQDefaults(&settings);
      for (int b=0;b<3;b++) {
        if (note.hz[b]) settings.bands[b].frequency=note.hz[b];
        settings.bands[b].gain=note.gain[b];
        if (note.q[b]) settings.bands[b].q=note.q[b];
      }
      step=&settings;
    }
    state->noteEQ[t].update(step,state->noteEQActive[t],target);
    bool editing=false;
    const auto* inst=t<state->audioProject.tracksCount ?
      state->audioCommands->instrumentFilter(state->audioProject,instrument,editing):nullptr;
    state->trackEQ[t].update(inst,state->trackEQActive[t],editing);
    const bool useNote=state->noteEQActive[t] || state->noteEQ[t].fading();
    const bool eq=state->trackEQActive[t] || state->trackEQ[t].fading();
    state->insertActive[t] = state->insertChains[t] &&
      (state->insertChains[t]->active() || (state->sidechainSourceMask & (1u << t)) || eq || useNote);
    if (t < state->audioProject.tracksCount && trackNeedsRender(state, t) &&
        (state->insertActive[t] || state->trackTilt[t].tailActive()))
      state->trackMixMask |= 1u << t;
    if (t < state->audioProject.tracksCount &&
        (trackNeedsRender(state, t) || (state->sidechainSourceMask & (1u << t))))
      memset(state->insertBuffer + (size_t)t * state->mixBufferSize, 0, requiredSize * sizeof(float));
  }
  state->audioMonitor->beginChunk(frames);
  memset(output, 0, requiredSize * sizeof(float));
  activeEffectBuses(state, hasReverb, hasDelay);
  if (!kOptimizeEffectBuses || *hasReverb)
    memset(state->reverbBuffer, 0, requiredSize * sizeof(float));
  if (!kOptimizeEffectBuses || *hasDelay)
    memset(state->delayBuffer, 0, requiredSize * sizeof(float));
  return 1;
}

static int sidechainTrack(int module, const uint8_t values[8]) {
  const int parameter = insertDuckSourceParameter(module);
  return parameter < 0 ? -1 : values[parameter] - (module == insertCompressor ? 3 : 1);
}
static const float* sidechainFor(ChipNomadState* state, int module, const uint8_t values[8]) {
  const int source = sidechainTrack(module, values);
  return source >= 0 && source < state->audioProject.tracksCount &&
         (state->sidechainSourceMask & (1u << source))
    ? state->sidechainBuffer + (size_t)(source +
        (insertSpatialModule(module) ? PROJECT_MAX_TRACKS : 0)) * (state->mixBufferSize / 2)
    : nullptr;
}

static void processTrackFilters(ChipNomadState* state, int frames) {
  for (int t = 0; t < state->audioProject.tracksCount; ++t) {
    if (!(state->trackMixMask & (1u << t)) || !trackNeedsRender(state, t)) continue;
    float* samples = state->insertBuffer + (size_t)t * state->mixBufferSize;
    TrackTilt& tilt = state->trackTilt[t];
    const uint8_t value = state->audioProject.trackTilt[t];
    const uint16_t pivot = state->audioProject.tiltPivotHz;
    // Stateful track filters must see the sum, never voice-by-voice histories.
    if (tilt.isNeutral(value, pivot)) {
      tilt.passThrough(samples[frames * 2 - 2], 0);
      tilt.passThrough(samples[frames * 2 - 1], 1);
    } else {
      for (int i = 0; i < frames * 2; ++i)
        samples[i] = tilt.process(samples[i], i & 1, value, pivot);
    }
    if (state->noteEQActive[t] || state->noteEQ[t].fading()) state->noteEQ[t].process(samples,frames);
    if ((state->trackEQActive[t] || state->trackEQ[t].fading()) && state->insertActive[t])
      state->trackEQ[t].process(samples, frames);
  }
}

static void captureSidechains(ChipNomadState* state, int frames) {
  for (int t = 0; t < state->audioProject.tracksCount; ++t) {
    if (!(state->sidechainSourceMask & (1u << t))) continue;
    const float* source = state->insertBuffer + (size_t)t * state->mixBufferSize;
    float* detector = state->sidechainBuffer + (size_t)t * (state->mixBufferSize / 2);
    float* spatial = state->spatialSidechainSourceMask & (1u << t)
      ? state->sidechainBuffer + (size_t)(PROJECT_MAX_TRACKS + t) * (state->mixBufferSize / 2)
      : nullptr;
    for (int i = 0; i < frames; ++i) {
      float left = source[i * 2], right = source[i * 2 + 1];
      left = std::isfinite(left) ? left : 0.0f;
      right = std::isfinite(right) ? right : 0.0f;
      detector[i] = left * 0.5f + right * 0.5f;
      if (spatial) spatial[i] = std::max(fabsf(left), fabsf(right));
    }
  }
}

static void renderChipTracks(ChipNomadState* state, int frames) {
  for (int chipIdx = 0; chipIdx < state->audioProject.chipsCount; ++chipIdx) {
    if (chipIdx >= state->audioProject.tracksCount || !trackNeedsRender(state, chipIdx)) continue;
    uint8_t instrumentIdx = state->playbackState.tracks[chipIdx].note.instrument;
    if (instrumentIdx >= PROJECT_MAX_INSTRUMENTS) continue;
    InstrumentType type = state->audioProject.instruments[instrumentIdx].type;
    if (type != InstrumentType::AY1 && type != InstrumentType::AY2 && type != InstrumentType::AYSample) continue;
    SoundChip* chip = state->chips[chipIdx];
    if (!chip) continue;
    float* rendered = state->mixBuffer;
    chip->render(rendered, frames);
    float gain = state->audioProject.trackVolume[chipIdx] / 100.0f * state->audioProject.instruments[instrumentIdx].volume / 255.0f;
    int instrumentPan = effectivePan(state, chipIdx, true);
    int trackPan = effectivePan(state, chipIdx, false);
    TrackPanMix pan = makeTrackPanMix(state, instrumentPan, trackPan);
    for (int i = 0; i < frames; ++i)
      mixTrackFrame(state, chipIdx,
                    rendered[i * 2] * gain, rendered[i * 2 + 1] * gain,
                    i, pan);
  }
  for (int owner = PROJECT_MAX_TRACKS; owner < voiceOwnerLimit(state); ++owner) {
    if (!voiceOwnerValid(state, owner)) continue;
    PlaybackTrackState* track = voiceOwnerState(state, owner);
    if (track->note.instrument >= PROJECT_MAX_INSTRUMENTS) continue;
    InstrumentType type = state->audioProject.instruments[track->note.instrument].type;
    if (type != InstrumentType::AY1 && type != InstrumentType::AY2 && type != InstrumentType::AYSample) continue;
    SoundChip* chip = state->layerAYChips[owner];
    const int physicalTrack = voiceOwnerTrack(owner);
    if (!chip || !trackNeedsRender(state, physicalTrack)) continue;
    float* rendered = state->mixBuffer;
    chip->render(rendered, frames);
    processLayerVoiceEQ(state, owner, 0, rendered, frames);
    captureVoiceMonitor(state, owner, rendered, frames, 2, 1.0f);
    captureVoiceMonitor(state, physicalTrack, rendered, frames, 2, 1.0f);
    float gain = state->audioProject.trackVolume[physicalTrack] / 100.0f *
      state->audioProject.instruments[track->note.instrument].volume / 255.0f * track->note.volume1 / 255.0f;
    TrackPanMix pan = makeVoiceOwnerPanMix(state, owner);
    for (int i = 0; i < frames; ++i) {
      mixTrackFrame(state, physicalTrack,
                    rendered[i * 2] * gain, rendered[i * 2 + 1] * gain,
                    i, pan, owner);
    }
  }
}

template <typename Voice>
static void renderMonoVoiceTracks(ChipNomadState* state, Voice* const voices[][CHORD_MAX_VOICES], int frames, bool includeReleaseSlots = false) {
  for (int owner = 0; owner < voiceOwnerLimit(state); ++owner) {
    if (!voiceOwnerValid(state, owner)) continue;
    const int trackIdx = voiceOwnerTrack(owner);
    PlaybackTrackState* voiceTrack = voiceOwnerState(state, owner);
    if (!trackNeedsRender(state, trackIdx)) continue;
    for (int slot = 0; slot < (includeReleaseSlots ? CHORD_MAX_VOICES : voiceTrack->chordVoiceCount); ++slot) {
      Voice* voice = voices[owner][slot];
      if (!voice || !voice->active()) continue;
      float* rendered = state->mixBuffer;
      voice->render(rendered, frames);
      if (owner >= PROJECT_MAX_TRACKS) {
        for (int i = frames - 1; i >= 0; --i) rendered[i * 2] = rendered[i * 2 + 1] = rendered[i];
        processLayerVoiceEQ(state, owner, slot, rendered, frames);
      }
      captureVoiceMonitor(state, owner, rendered, frames, owner >= PROJECT_MAX_TRACKS ? 2 : 1, voice->envelopeLevel());
      if (owner >= PROJECT_MAX_TRACKS)
        captureVoiceMonitor(state, trackIdx, rendered, frames, 2, voice->envelopeLevel());
      float trackGain = state->audioProject.trackVolume[trackIdx] / 100.0f;
      TrackPanMix pan = makeVoiceOwnerPanMix(state, owner);
      for (int i = 0; i < frames; ++i) {
        float left = rendered[owner >= PROJECT_MAX_TRACKS ? i * 2 : i] * 0.25f * trackGain;
        float right = rendered[owner >= PROJECT_MAX_TRACKS ? i * 2 + 1 : i] * 0.25f * trackGain;
        mixTrackFrame(state, trackIdx, left, right, i, pan, owner);
      }
    }
  }
}

template <typename Voice>
static void renderStereoVoiceTracks(ChipNomadState* state, Voice* const voices[][CHORD_MAX_VOICES], int frames, bool includeReleaseSlots = false) {
  for (int owner = 0; owner < voiceOwnerLimit(state); ++owner) {
    if (!voiceOwnerValid(state, owner)) continue;
    const int trackIdx = voiceOwnerTrack(owner);
    PlaybackTrackState* voiceTrack = voiceOwnerState(state, owner);
    if (!trackNeedsRender(state, trackIdx)) continue;
    for (int slot = 0; slot < (includeReleaseSlots ? CHORD_MAX_VOICES : voiceTrack->chordVoiceCount); ++slot) {
      Voice* voice = voices[owner][slot];
      if (!voice) continue;
      float* rendered = state->mixBuffer;
      int prefix=0;
      if constexpr (std::is_same_v<Voice,SampleVoice>) {
        // Only this voice is split. Delay counts frames across callbacks, never
        // samples per channel. A dormant voice can also have a scheduled hit.
        if (!slot && owner<PROJECT_MAX_TRACKS && voiceTrack->drift.delay>0) {
          auto& delay=voiceTrack->drift.delay;
          prefix=std::min(delay,frames);
          voice->render(rendered,prefix);
          delay-=prefix;
          if (!delay) {
            updateSampleVoices(state,owner);
            state->audioCommands->evolve.trigger(*voice,owner,*state);
          }
        }
      }
      if (!prefix && !voice->active()) continue;
      if (prefix<frames) voice->render(rendered+2*prefix,frames-prefix);
      processLayerVoiceEQ(state, owner, slot, rendered, frames);
      captureVoiceMonitor(state, owner, rendered, frames, 2, voice->envelopeLevel());
      if (owner >= PROJECT_MAX_TRACKS)
        captureVoiceMonitor(state, trackIdx, rendered, frames, 2, voice->envelopeLevel());
      float gain = state->audioProject.trackVolume[trackIdx] / 100.0f;
      TrackPanMix pan = makeVoiceOwnerPanMix(state, owner);
      for (int i = 0; i < frames; ++i) {
        mixTrackFrame(state, trackIdx,
                      rendered[i * 2] * gain, rendered[i * 2 + 1] * gain,
                      i, pan, owner);
      }
    }
  }
}

static void updateInsertValues(ChipNomadState* state) {
  for (int t = 0; t < state->audioProject.tracksCount; ++t) {
    auto& track = state->playbackState.tracks[t];
    for (int slot = 0; slot < 2; ++slot) {
      const auto& c = state->audioProject.trackInserts[t][slot];
      const auto& d = insertDescriptor(c.module);
      for (int p = 0; p < d.count; ++p) {
        int value = track.inserts.valid[slot] & (1 << p) ? track.inserts.values[slot][p] : c.values[p];
        int range = insertParameterMaximum(c.module, p);
        // Keep existing songs' modulation depth when extending the pattern catalogue.
        if (c.module == insertTranceGate && p == 0) range = tranceGateUserFirst - 1;
        if (c.module == insertTranceGate && (p == 2 || p == 4)) range = 15;
        if (d.parameters[p].mapping != InsertMapping::discrete) value = slewEngineFX(&track, (FX)(fxF11 + slot * 8 + p), value);
        int mode = track.inserts.valid[slot] & 1 ? track.inserts.values[slot][0] : c.values[0];
        if (insertParameterModulatable(c.module, p, mode) && track.note.instrument != EMPTY_VALUE_8) {
          auto type = state->audioProject.instruments[track.note.instrument].type;
          for (auto& mod : track.note.modulation) {
            if (!mod.modulation || instrumentGenericModDestination(type, mod.modulation->destination) != genericModFirstInsert + slot * 8 + p) continue;
            int offset = playbackModScaleToRange(mod.outValue, range);
            value = modulationIsAdditive(mod.modulation->type) || mod.modulation->type == ModulationType::SLFO || mod.modulation->type == ModulationType::FLFO ? value + offset : offset;
          }
        }
        state->insertValues[t][slot][p] = insertClamp(c.module, p, value);
      }
    }
  }
}

static bool appendClapParameterEventById(ClapRuntime* runtime, uint32_t id,
    double normalized, chipnomad::clap_host::Event* events, uint32_t* count) {
  if (!runtime || *count >= ClapRuntime::eventCapacity +
      CLAP_INSTRUMENT_PARAMETER_COUNT + CLAP_ADSR_PARAMETER_COUNT)
    return false;
  if (id == UINT32_MAX) return true;
  const auto range = std::lower_bound(runtime->parameterRanges.begin(),
    runtime->parameterRanges.end(), id,
    [](const ClapRuntime::ParameterRange& item, uint32_t value) { return item.id < value; });
  if (range == runtime->parameterRanges.end() || range->id != id) return true;
  normalized = std::max(0.0, std::min(1.0, normalized));
  chipnomad::clap_host::Event event{};
  event.type = chipnomad::clap_host::Event::Type::parameter;
  event.parameter_id = id;
  event.value = range->minimum + normalized * (range->maximum - range->minimum);
  events[(*count)++] = event;
  return true;
}

static bool appendClapParameterEvent(ClapRuntime* runtime, const ClapPluginConfig& config,
    int slot, double normalized, chipnomad::clap_host::Event* events, uint32_t* count) {
  if (slot < 0 || slot >= config.parameterCount || slot >= CLAP_INSTRUMENT_PARAMETER_COUNT)
    return false;
  return appendClapParameterEventById(runtime, config.parameterIds[slot], normalized,
    events, count);
}

static void processClapInstrument(ChipNomadState* state, int owner, int instrumentIndex,
                                  int frames, PlaybackTrackState* track) {
  ClapRuntime* runtime = state->audioCommands->clapInstrumentRuntime(owner, instrumentIndex);
  if (!runtime || !runtime->processing.load(std::memory_order_relaxed) ||
      runtime->failed.load(std::memory_order_relaxed)) return;
  const Instrument& instrument = state->audioProject.instruments[instrumentIndex];
  const ClapPluginConfig& config = instrument.chip.clap;
  std::array<chipnomad::clap_host::Event,
    ClapRuntime::eventCapacity + CLAP_INSTRUMENT_PARAMETER_COUNT + CLAP_ADSR_PARAMETER_COUNT> events{};
  uint32_t eventCount = 0;
  for (int slot = 0; slot < config.parameterCount &&
       slot < CLAP_INSTRUMENT_PARAMETER_COUNT; ++slot) {
    double normalized = config.parameterValues[slot];
    if (track->note.instrument == instrumentIndex &&
        (config.modulatableParameterMask & (1u << slot))) {
      const FX fx = (FX)clapParameterFX(slot);
      if (track->note.fx[fx].isOn) normalized = track->note.fx[fx].fxValue / 255.0;
      for (const auto& modulation : track->note.modulation) {
        if (!modulation.modulation ||
            instrumentGenericModDestination(instrument.type,
              modulation.modulation->destination) != clapParameterModDestination(slot))
          continue;
        const int base = (int)(normalized * 255.0 + 0.5);
        const int offset = playbackModScaleToRange(modulation.outValue, 255);
        normalized = clampInt(modulationIsAdditive(modulation.modulation->type)
          ? base + offset : offset, 0, 255) / 255.0;
      }
    }
    if (!appendClapParameterEvent(runtime, config, slot, normalized,
        events.data(), &eventCount)) {
      runtime->failed.store(true, std::memory_order_relaxed);
      runtime->pendingCount = 0;
      return;
    }
  }
  for (int slot = 0; slot < CLAP_ADSR_PARAMETER_COUNT; ++slot) {
    if (!(config.adsrParameterMask & (1u << slot))) continue;
    double normalized = config.adsrParameterValues[slot];
    if (track->note.instrument == instrumentIndex &&
        (config.modulatableAdsrMask & (1u << slot))) {
      const FX fx = (FX)(fxCLP9 + slot);
      if (track->note.fx[fx].isOn) normalized = track->note.fx[fx].fxValue / 255.0;
      for (const auto& modulation : track->note.modulation) {
        if (!modulation.modulation ||
            instrumentGenericModDestination(instrument.type,
              modulation.modulation->destination) != genericModFirstClapADSR + slot)
          continue;
        const int base = (int)(normalized * 255.0 + 0.5);
        const int offset = playbackModScaleToRange(modulation.outValue, 255);
        normalized = clampInt(modulationIsAdditive(modulation.modulation->type)
          ? base + offset : offset, 0, 255) / 255.0;
      }
    }
    if (!appendClapParameterEventById(runtime, config.adsrParameterIds[slot],
        normalized, events.data(), &eventCount)) {
      runtime->failed.store(true, std::memory_order_relaxed);
      runtime->pendingCount = 0;
      return;
    }
  }
  if (eventCount + runtime->pendingCount > events.size()) {
    runtime->failed.store(true, std::memory_order_relaxed);
    runtime->pendingCount = 0;
    return;
  }
  for (uint32_t i = 0; i < runtime->pendingCount; ++i)
    events[eventCount++] = runtime->pendingEvents[i];
  runtime->pendingCount = 0;
  std::fill(runtime->inputLeft.begin(), runtime->inputLeft.begin() + frames, 0.0f);
  std::fill(runtime->inputRight.begin(), runtime->inputRight.begin() + frames, 0.0f);
  if (!runtime->plugin->process(runtime->inputLeft.data(), runtime->inputRight.data(),
      runtime->outputLeft.data(), runtime->outputRight.data(), frames,
      events.data(), eventCount)) {
    runtime->failed.store(true, std::memory_order_relaxed);
    return;
  }
  const int trackIndex = voiceOwnerTrack(owner);
  if (!trackNeedsRender(state, trackIndex)) return;
  float* rendered = state->mixBuffer;
  for (int i = 0; i < frames; ++i) {
    const float left = std::isfinite(runtime->outputLeft[i]) ? runtime->outputLeft[i] : 0.0f;
    const float right = std::isfinite(runtime->outputRight[i]) ? runtime->outputRight[i] : 0.0f;
    rendered[i * 2] = left;
    rendered[i * 2 + 1] = right;
  }
  if (owner >= PROJECT_MAX_TRACKS)
    processLayerVoiceEQ(state, owner, 0, rendered, frames);
  captureVoiceMonitor(state, owner, rendered, frames, 2, 1.0f);
  if (owner >= PROJECT_MAX_TRACKS)
    captureVoiceMonitor(state, trackIndex, rendered, frames, 2, 1.0f);
  float gain = state->audioProject.trackVolume[trackIndex] / 100.0f *
    instrument.volume / 255.0f;
  if (owner >= PROJECT_MAX_TRACKS) gain *= track->note.volume1 / 255.0f;
  const TrackPanMix pan = makeVoiceOwnerPanMix(state, owner);
  for (int i = 0; i < frames; ++i)
    mixTrackFrame(state, trackIndex, rendered[i * 2] * gain,
      rendered[i * 2 + 1] * gain, i, pan, owner);
}

static void renderClapInstruments(ChipNomadState* state, int frames) {
  for (int owner = 0; owner < voiceOwnerLimit(state); ++owner) {
    if (!voiceOwnerValid(state, owner)) continue;
    PlaybackTrackState* track = voiceOwnerState(state, owner);
    for (int instrument = 0; instrument < PROJECT_MAX_INSTRUMENTS; ++instrument)
      if (state->audioProject.instruments[instrument].type == InstrumentType::Clap)
        processClapInstrument(state, owner, instrument, frames, track);
  }
}

struct ClapInsertProcessContext {
  ChipNomadState* state;
  int chain;
};

static bool processClapInsert(void* opaque, int slot, float* left, float* right,
    int frames, const uint8_t values[8]) {
  auto* context = static_cast<ClapInsertProcessContext*>(opaque);
  ClapRuntime* runtime = context->state->audioCommands->clapInsertRuntime(context->chain, slot);
  if (!runtime || !runtime->processing.load(std::memory_order_relaxed) ||
      runtime->failed.load(std::memory_order_relaxed)) return false;
  const InsertConfig& config = context->chain == PROJECT_MAX_TRACKS
    ? context->state->audioProject.masterInserts[slot]
    : context->state->audioProject.trackInserts[context->chain][slot];
  std::array<chipnomad::clap_host::Event,
    ClapRuntime::eventCapacity + CLAP_INSTRUMENT_PARAMETER_COUNT + CLAP_ADSR_PARAMETER_COUNT> events{};
  uint32_t eventCount = 0;
  for (int parameter = 0; parameter < config.clap.parameterCount &&
       parameter < CLAP_SELECTED_PARAMETER_COUNT; ++parameter) {
    if (!appendClapParameterEvent(runtime, config.clap, parameter,
        values[parameter] / 255.0, events.data(), &eventCount)) {
      runtime->failed.store(true, std::memory_order_relaxed);
      return false;
    }
  }
  for (int i = 0; i < frames; ++i) {
    runtime->inputLeft[i] = left[i];
    runtime->inputRight[i] = right[i];
  }
  if (!runtime->plugin->process(runtime->inputLeft.data(), runtime->inputRight.data(),
      runtime->outputLeft.data(), runtime->outputRight.data(), frames,
      events.data(), eventCount)) {
    runtime->failed.store(true, std::memory_order_relaxed);
    return false;
  }
  for (int i = 0; i < frames; ++i) {
    left[i] = std::isfinite(runtime->outputLeft[i]) ? runtime->outputLeft[i] : 0.0f;
    right[i] = std::isfinite(runtime->outputRight[i]) ? runtime->outputRight[i] : 0.0f;
  }
  return true;
}

static void processTrackMix(ChipNomadState* state, float* output, int frames) {
  for (int t = 0; t < state->audioProject.tracksCount; ++t) {
    if (!(state->trackMixMask & (1u << t)) || !trackNeedsRender(state, t)) {
      state->audioCommands->sends[t] = {};
      continue;
    }
    float* samples = state->insertBuffer + (size_t)t * state->mixBufferSize;
    if (state->insertActive[t]) {
      const float* sidechain[2] = {
        sidechainFor(state, state->audioProject.trackInserts[t][0].module, state->insertValues[t][0]),
        sidechainFor(state, state->audioProject.trackInserts[t][1].module, state->insertValues[t][1])
      };
      ClapInsertProcessContext clapContext{state, t};
      state->insertChains[t]->process(samples, frames, state->insertValues[t], sidechain,
        state->audioProject.ayWavetables, processClapInsert, &clapContext);
    }
    if ((state->audioInputRoutedTrackMask | state->audioModTrackMask) & (1u << t))
      memcpy(state->audioInputTrackCurrent + (size_t)t * state->mixBufferSize,
             samples, (size_t)frames * 2 * sizeof(float));
    if (!state->playbackState.trackEnabled[t]) continue;
    auto& ramps = state->audioCommands->sends[t];
    const float reverbTarget = effectiveTrackSend(state, t, true);
    const float delayTarget = effectiveTrackSend(state, t, false);
    float reverb = reverbTarget, delay = delayTarget;
    const int rampSamples = 2 * std::max(ramps.reverb.remaining, ramps.delay.remaining);
    bool excludeFromMaster = state->masterSidechainExcludeMask & (1u << t);
    bool routed = state->audioInputRoutedTrackMask & (1u << t);
    for (int i = 0; i < frames * 2; ++i) {
      if (i < rampSamples && !(i & 1)) {
        reverb = ramps.reverb.next(reverbTarget);
        delay = ramps.delay.next(delayTarget);
      }
      float sample = samples[i], previous = output[i];
      state->audioMonitor->add(t, i, sample);
      if (audioRecorderWantsTrackSample(t))
        audioRecorderCaptureTrackSample(t, i, sample);
      if (!excludeFromMaster && !routed) output[i] += sample;
      if (!routed && reverb != 0.0f) state->reverbBuffer[i] += sample * reverb;
      if (!routed && delay != 0.0f) state->delayBuffer[i] += sample * delay;
      if ((excludeFromMaster ? fabsf(sample) > 1.0f :
           fabsf(output[i]) > 1.0f && fabsf(output[i]) > fabsf(previous)))
        state->trackClipping[t] = AUDIO_OVERLOAD_COOLDOWN_FRAMES;
    }
  }
}

static void processMasterMix(ChipNomadState* state, float* output, int frames,
                             bool hasReverb, bool hasDelay) {
  // An effect runs while any track sends to it, and keeps running on silence
  // until its tail has died away, so per-note sends (RSN/DSN) ring out like a
  // mixer send instead of stopping at the next note.
  state->masterEffects->process(hasReverb ? state->reverbBuffer : NULL,
                                hasDelay ? state->delayBuffer : NULL, output, frames, &state->audioProject);
  if (state->masterInsertChain && state->masterInsertChain->active()) {
    uint8_t values[2][8];
    for (int slot = 0; slot < 2; ++slot) memcpy(values[slot], state->audioProject.masterInserts[slot].values, 8);
    const float* sidechain[2] = {
      sidechainFor(state, state->audioProject.masterInserts[0].module, values[0]),
      sidechainFor(state, state->audioProject.masterInserts[1].module, values[1])
    };
    ClapInsertProcessContext clapContext{state, PROJECT_MAX_TRACKS};
    state->masterInsertChain->process(output, frames, values, sidechain,
      state->audioProject.ayWavetables, processClapInsert, &clapContext);
  }
  for (int t = 0; t < state->audioProject.tracksCount; ++t)
    if ((state->masterSidechainExcludeMask & (1u << t)) &&
        !(state->audioInputRoutedTrackMask & (1u << t))) {
      const float* source = state->insertBuffer + (size_t)t * state->mixBufferSize;
      for (int i = 0; i < frames * 2; ++i) output[i] += source[i];
    }
  const auto& edit=state->audioCommands->edit;
  const bool editing=edit.scope==EQPreview::master;
  const auto* settings=editing ? (edit.bypass ? nullptr:&edit.eq) :
    (state->audioProject.grooveSettings.masterBypass ? nullptr:&state->audioProject.masterEQ);
  state->masterEQ.update(settings,state->masterEQActive,editing);
  if (state->masterEQActive || state->masterEQ.fading()) state->masterEQ.process(output,frames);
  for (int i = 0; i < frames * 2; ++i) {
    output[i] *= state->mixVolume;
    if (output[i] > 1.0f || output[i] < -1.0f) state->audioOverload = AUDIO_OVERLOAD_COOLDOWN_FRAMES;
  }
}

int chipnomadRender(ChipNomadState* state, float* buffer, int samples, const float* liveInput) {
  if (!state || !buffer || samples <= 0 || samples > INT_MAX / 2) return 0;
  state->audioCommands->serviceClapAudio();
  // Real wall-clock reference for this callback: a row that lands N samples
  // into it is due N/sampleRate seconds after "now", not "now" itself - see
  // midiRouterEmitNoteOn for why this matters (this callback can compute
  // several rows' worth of MIDI events well ahead of when they actually
  // play).
  uint64_t callbackStartMicros = midiRouterNowMicros();
  if ((int)state->frameSampleCounter > 0 && state->audioCommands->applyMidiCommands(state)) {
    const int wasPlaying = playbackIsPlaying(&state->playbackState);
    const uint8_t changed = playbackApplyPendingMidiInput(&state->playbackState);
    state->audioCommands->recordPendingMidi();
    if (changed) {
      if (!wasPlaying && playbackIsPlaying(&state->playbackState)) {
        resetPlaybackAudio(state);
        if (state->masterInsertChain) state->masterInsertChain->reset();
      }
      state->layerVoiceTrackMask |= state->playbackState.layerTrackMask;
      updateVoiceOwnerCount(state);
      for (int t = 0; t < state->audioProject.tracksCount; ++t) {
        if (!(changed & (1u << t))) continue;
        auto& track = state->playbackState.tracks[t];
        track.liveInstrument = EMPTY_VALUE_8;
        if (state->insertChains[t]) {
          if (track.insertReset != state->insertResetSeen[t]) state->insertChains[t]->reset();
          if (track.note.noteTriggered) state->insertChains[t]->trigger();
        }
        state->insertResetSeen[t] = track.insertReset;
      }
      updateInstrumentVoices(state, callbackStartMicros);
      updateInsertValues(state);
      if (playbackIsPlaying(&state->playbackState) && state->opllPreviewTrack >= 0)
        stopStandalonePreview(state);
    }
  }
  state->audioMonitor->beginRender();
  int samplesLeft = samples;
  while (samplesLeft > 0) {
    uint64_t dueMicros = callbackStartMicros +
      (uint64_t)((double)(samples - samplesLeft) * 1000000.0 / state->sampleRate);
    if ((int)state->frameSampleCounter == 0 && advancePlaybackFrame(state, dueMicros)) {
      // Finish the output transition even when all voices are already stopped.
      // Keep the clock at a boundary so an idle callback cannot resume stale
      // engine output, and queued starts are consumed on the next callback.
      state->frameSampleCounter = 0;
      // No more voice rendering follows this boundary. The common output
      // fade replaces SoundFont's per-voice tails and releases their activity.
      for (int t = 0; t < PROJECT_MAX_TRACKS; ++t)
        for (int v = 0; v < CHORD_MAX_VOICES; ++v)
          if (state->soundbankVoices[t][v]) state->soundbankVoices[t][v]->stopImmediately();
      for (int t = 0; t < PROJECT_MAX_TRACKS; ++t)
        for (int v = 0; v < CHORD_MAX_VOICES; ++v)
          if (state->sampleVoices[t][v]) state->sampleVoices[t][v]->stopImmediately();
      auto& transition = state->stopTransition;
      if (!transition.pending && !transition.remaining &&
          (transition.last[0] != 0 || transition.last[1] != 0) &&
          !state->playbackState.stopRange.enabled)
        transition.begin(state->sampleRate);
      const int frames = std::min(samplesLeft, transition.pending ? transition.length : transition.remaining);
      if (frames > 0) {
        float* output = buffer + (samples - samplesLeft) * 2;
        memset(output, 0, frames * 2 * sizeof(float));
        transition.process(output, frames);
        state->audioMonitor->beginChunk(frames);
        state->audioMonitor->finishChunk(output, frames, state->sampleRate);
        samplesLeft -= frames;
      }
      break;
    }
    int frames = (int)state->frameSampleCounter < samplesLeft ? (int)state->frameSampleCounter : samplesLeft;
    updateAudioInputRoutedTracks(state);
    if (state->audioInputRoutedTrackMask)
      frames = std::min(frames, AUDIO_INPUT_ROUTE_DELAY_FRAMES - state->audioInputRoutePosition);
    for (int owner = 0; owner < voiceOwnerLimit(state); ++owner)
      if (state->audioCrossOwners[owner])
        memset(state->audioCrossBuffer[owner], 0, sizeof(state->audioCrossBuffer[owner]));
    const int modulationFrames = audioRateModulationFrames(state);
    if (modulationFrames > 0) {
      frames = std::min(frames, modulationFrames);
      prepareAudioWaveSamples(state, frames);
      updateAudioRateModulations(state, frames);
    }
    float* output = buffer + (samples - samplesLeft) * 2;
    bool hasReverb, hasDelay;
    if (!prepareRenderChunk(state, output, frames, &hasReverb, &hasDelay)) return 0;
    // Track-bounce capture bracket: the capture sites only run for tracks
    // with an active voice, so the chunk end fills the remainder with
    // silence - without this, rests between notes would be missing from a
    // bounce and the recording would play back fast.
    audioRecorderBeginTrackChunk();
    renderChipTracks(state, frames);
    renderMonoVoiceTracks(state, state->braidsVoices, frames);
    // Removed chord slots may still have a short de-click tail after KILL.
    renderStereoVoiceTracks(state, state->soundbankVoices, frames, true);
    // Sample voices keep the same short de-click tail after KILL/retrigger.
    renderStereoVoiceTracks(state, state->sampleVoices, frames, true);
    for (int t = 0; t < voiceOwnerLimit(state); ++t) {
      if (!voiceOwnerValid(state, t)) continue;
      int instrumentIdx = voiceOwnerState(state, t)->note.instrument;
      const Instrument* instrument = instrumentIdx < PROJECT_MAX_INSTRUMENTS
        ? &state->audioProject.instruments[instrumentIdx] : nullptr;
      int source = instrument && instrument->type == InstrumentType::AudioIn
        ? (int)instrument->audioInputSource : 0;
      const float* input = source > 0 && source <= PROJECT_MAX_TRACKS
        ? state->audioInputRouteDelay[source - 1] + state->audioInputRoutePosition * 2
        : (liveInput ? liveInput + (samples - samplesLeft) * 2 : nullptr);
      for (auto* voice : state->audioInputVoices[t])
        if (voice) voice->setInput(input, (size_t)frames);
    }
    renderStereoVoiceTracks(state, state->audioInputVoices, frames, true);
    renderStereoVoiceTracks(state, state->scwfVoices, frames);
    renderMonoVoiceTracks(state, state->plaitsVoices, frames);
    renderMonoVoiceTracks(state, state->plaitsAltVoices, frames);
    renderMonoVoiceTracks(state, state->achchidVoices, frames);
    renderMonoVoiceTracks(state, state->drumSynthVoices, frames, true);
    renderStereoVoiceTracks(state, state->monkVoices, frames, true);
    renderMonoVoiceTracks(state, state->mmeVoices, frames);
    renderMonoVoiceTracks(state,state->sinteredVoices,frames,true);
    renderMonoVoiceTracks(state, state->bass808Voices, frames);
    renderMonoVoiceTracks(state, state->opllVoices, frames);
    for(int t=0;t<voiceOwnerLimit(state);++t) {
      if (!voiceOwnerValid(state, t)) continue;
      const int physicalTrack = voiceOwnerTrack(t);
      auto* part=state->dx7Parts[t];
      int instrument=voiceOwnerState(state,t)->note.instrument;
      bool dx7Selected=instrument!=EMPTY_VALUE_8&&state->audioProject.instruments[instrument].type==InstrumentType::DX7;
      if (!part || (!part->active() && !dx7Selected)) continue;
      float* rendered = state->mixBuffer;
      part->render(rendered,frames);
      if(!trackNeedsRender(state, physicalTrack))continue;
      for (int i = frames - 1; i >= 0; --i) rendered[i * 2] = rendered[i * 2 + 1] = rendered[i];
      processLayerVoiceEQ(state, t, 0, rendered, frames);
      captureVoiceMonitor(state,t,rendered,frames,2,part->envelopeLevel());
      if(t>=PROJECT_MAX_TRACKS)captureVoiceMonitor(state,physicalTrack,rendered,frames,2,part->envelopeLevel());
      float gain=state->audioProject.trackVolume[physicalTrack]/100.f*.25f;
      TrackPanMix pan = makeVoiceOwnerPanMix(state, t);
      for(int i=0;i<frames;++i) {
        mixTrackFrame(state,physicalTrack,rendered[i*2]*gain,rendered[i*2+1]*gain,i,pan,t);
      }
    }

    renderStereoVoiceTracks(state,state->fourOpVoices,frames);
    renderStereoVoiceTracks(state,state->oplVoices,frames);
    renderMonoVoiceTracks(state,state->simpleChipVoices,frames,true);
    renderClapInstruments(state, frames);
    SIDVoice* sidPool[VOICE_OWNER_COUNT*CHORD_MAX_VOICES];int sidCount=0;
    // Order roots first across tracks; deterministic stealing retains new roots.
    if (state->sidVoices[0][0]) {
      for(int slot=0;slot<CHORD_MAX_VOICES;++slot)for(int t=0;t<voiceOwnerLimit(state);++t)
        if(voiceOwnerValid(state,t)&&state->sidVoices[t][slot])sidPool[sidCount++]=state->sidVoices[t][slot];
      limitSIDVoices(sidPool,sidCount,4);
    }
    renderMonoVoiceTracks(state,state->sidVoices,frames);
    if (state->opllPreviewTrack >= 0 && trackNeedsRender(state, state->opllPreviewTrack)) {
      const int track = state->opllPreviewTrack;
      bool opl = state->chipPreviewType == InstrumentType::Monk || isOPL(state->chipPreviewType)||isFourOp(state->chipPreviewType);
      if(state->chipPreviewType==InstrumentType::Monk)state->monkPreview->render(state->mixBuffer,frames);else if(state->chipPreviewType==InstrumentType::SID)state->sidPreview->render(state->mixBuffer,frames);else if(state->chipPreviewType==InstrumentType::DX7)state->dx7Preview->render(state->mixBuffer,frames);else if(isFourOp(state->chipPreviewType))state->fourOpPreview->render(state->mixBuffer,frames);else if (opl) state->oplPreview->render(state->mixBuffer,frames);else if(isSimpleChip(state->chipPreviewType))state->simpleChipPreview->render(state->mixBuffer,frames);else state->opllPreview->render(state->mixBuffer, frames);
      float gain = state->audioProject.trackVolume[track] / 100.0f * (opl ? 1.0f : 0.25f);
      int instrumentPan = effectivePan(state, track, true);
      int trackPan = effectivePan(state, track, false);
      TrackPanMix pan = makeTrackPanMix(state, instrumentPan, trackPan);
      for (int i = 0; i < frames; ++i) {
        float left = state->mixBuffer[opl ? i * 2 : i] * gain;
        float right = state->mixBuffer[opl ? i * 2 + 1 : i] * gain;
        mixTrackFrame(state, track, left, right, i, pan);
      }
    }
    processAudioCrossOwners(state, frames);
    processTrackFilters(state, frames);
    captureSidechains(state, frames);
    processTrackMix(state, output, frames);
    processMasterMix(state, output, frames, hasReverb, hasDelay);
    state->stopTransition.process(output, frames);
    state->audioMonitor->finishChunk(output, frames, state->sampleRate);
    audioRecorderEndTrackChunk(frames);
    if (state->audioInputRoutedTrackMask) {
      for (int source = 0; source < PROJECT_MAX_TRACKS; ++source)
        if (state->audioInputRoutedTrackMask & (1u << source)) {
          float* destination = state->audioInputRouteDelay[source] + state->audioInputRoutePosition * 2;
          if (source < state->audioProject.tracksCount)
            memcpy(destination, state->audioInputTrackCurrent + (size_t)source * state->mixBufferSize,
                   (size_t)frames * 2 * sizeof(float));
          else
            memset(destination, 0, (size_t)frames * 2 * sizeof(float));
        }
      state->audioInputRoutePosition = (state->audioInputRoutePosition + frames) % AUDIO_INPUT_ROUTE_DELAY_FRAMES;
    }
    if (state->audioInputRoutedTrackMask | state->audioModTrackMask) {
      for (int source = 0; source < state->audioProject.tracksCount; ++source) {
        if (!(state->audioWaveTrackMask & (1u << source))) continue;
        const float* input = state->audioInputTrackCurrent + (size_t)source * state->mixBufferSize;
        for (int i = 0; i < frames; ++i)
          state->audioWaveHistory[source][(state->audioWavePosition + i) & 63] = (input[i * 2] + input[i * 2 + 1]) * 0.5f;
      }
      state->audioWavePosition = (state->audioWavePosition + frames) & 63;
      float* previous = state->audioInputTrackPrevious;
      state->audioInputTrackPrevious = state->audioInputTrackCurrent;
      state->audioInputTrackCurrent = previous;
      state->audioInputTrackPreviousFrames = frames;
    }
    samplesLeft -= frames;
    state->frameSampleCounter -= (float)frames;
  }
  if (samplesLeft > 0) memset(buffer + (samples - samplesLeft) * 2, 0, samplesLeft * 2 * sizeof(float));
  if (samplesLeft > 0) {
    state->audioMonitor->beginChunk(samplesLeft);
    state->audioMonitor->finishChunk(buffer + (samples - samplesLeft) * 2, samplesLeft, state->sampleRate);
  }
  state->audioMonitor->publish();
  state->audioCommands->collectSpectrum(buffer,samples);
  return samples - samplesLeft;
}

static float envelopeTime(uint8_t value) {
  float normalized = value / 255.0f;
  return normalized * normalized * 5.0f;
}

static void applyVoiceEvents(ChipNomadState* state, uint64_t dueMicros) {
  Project* project = &state->audioProject;
  for (int trackIdx = 0; trackIdx < voiceOwnerLimit(state); ++trackIdx) {
    if (!voiceOwnerValid(state, trackIdx)) continue;
    PlaybackTrackState* track = voiceOwnerState(state, trackIdx);

    // MC1-MC4 row FX (see playback_fx_midi.cpp): independent of note
    // trigger/release, so this runs even on a row that only carries a CC
    // change. Only meaningful for a MIDI Out instrument; the FX is silently
    // inert (already recorded as pending, just dropped here) on any other
    // instrument type since a raw CC number has no equivalent there.
    for (int slot = 0; slot < 4; ++slot) {
      if (!track->midiCCPending[slot]) continue;
      track->midiCCPending[slot] = 0;
      if (track->note.instrument == EMPTY_VALUE_8) continue;
      Instrument* instrument = &project->instruments[track->note.instrument];
      if (instrument->type != InstrumentType::Midi) continue;
      uint8_t ccNumber = instrument->chip.midi.ccNumber[slot];
      if (ccNumber == EMPTY_VALUE_8) continue;
      uint8_t channel = instrument->chip.midi.channel & 0x0f;
      uint8_t value = (uint8_t)(track->midiCCValue[slot] * 127 / 255);
      midiRouterEmitCC(state->midiRouter, channel, ccNumber, value, dueMicros);
    }

    if (track->note.instrument == EMPTY_VALUE_8 ||
        project->instruments[track->note.instrument].type != InstrumentType::Midi)
      midiRouterReleaseOwner(state->midiRouter, trackIdx, dueMicros);
    if (!track->note.noteTriggered && !track->note.noteReleased && !track->note.noteKilled) continue;
    if (track->note.instrument == EMPTY_VALUE_8) continue;
    auto applyEvent = [&](auto* voices) {
      for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) {
        if (track->note.noteKilled || (track->note.noteTriggered && slot >= track->chordVoiceCount))
          voices[slot]->kill();
        else if (track->note.noteTriggered) {
          if constexpr (std::is_same_v<decltype(voices),SampleVoice**>) {
            state->audioCommands->evolve.trigger(*voices[slot],trackIdx,*state);
          } else voices[slot]->noteOn();
        }
        else voices[slot]->noteOff();
      }
    };
    switch (project->instruments[track->note.instrument].type) {
      case InstrumentType::SoundFont:
        if (track->note.noteTriggered)
          for (int incoming = 0; incoming < track->chordVoiceCount; ++incoming)
            for (int t = 0; t < voiceOwnerLimit(state); ++t) if (voiceOwnerValid(state, t))
              for (int v = 0; v < CHORD_MAX_VOICES; ++v)
                if (state->soundbankVoices[t][v])
                  state->soundbankVoices[t][v]->chokeFrom(
                      *state->soundbankVoices[trackIdx][incoming]);
        applyEvent(state->soundbankVoices[trackIdx]);
        break;
      case InstrumentType::AudioIn:
        applyEvent(state->audioInputVoices[trackIdx]);
        break;
      case InstrumentType::Sample:
        if (trackIdx<PROJECT_MAX_TRACKS && track->drift.delay && track->note.noteTriggered) {
          for (int slot=1;slot<CHORD_MAX_VOICES;++slot) state->sampleVoices[trackIdx][slot]->kill();
        } else applyEvent(state->sampleVoices[trackIdx]);
        break;
      case InstrumentType::SCWF:
      case InstrumentType::BYOWTBL:
        applyEvent(state->scwfVoices[trackIdx]);
        break;
      case InstrumentType::Braids:
        applyEvent(state->braidsVoices[trackIdx]);
        break;
      case InstrumentType::Plaits:
        applyEvent(state->plaitsVoices[trackIdx]);
        break;
      case InstrumentType::PlaitsAlt:
        applyEvent(state->plaitsAltVoices[trackIdx]);
        break;
      case InstrumentType::AChChid:
        for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) {
          AChChidVoice* voice = state->achchidVoices[trackIdx][slot];
          if (track->note.noteKilled || (track->note.noteTriggered && slot >= track->chordVoiceCount)) voice->kill();
          else if (track->note.noteTriggered) {
            PlaybackFXState* slide = &track->note.fx[fxASL];
            voice->noteOn(track->chordPitchFinal[slot], track->note.accent != 0, slide->isOn != 0, slide->fxValue);
          } else voice->noteOff();
        }
        break;
      case InstrumentType::DigiSophie:
      case InstrumentType::DrumSynth:
        for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot)
          if (track->note.noteKilled || (track->note.noteTriggered && slot >= track->chordVoiceCount)) state->drumSynthVoices[trackIdx][slot]->kill();
          else if (track->note.noteTriggered) state->drumSynthVoices[trackIdx][slot]->noteOn();
          else if (track->note.noteReleased) state->drumSynthVoices[trackIdx][slot]->noteOff();
        break;
      case InstrumentType::SID:
        applyEvent(state->sidVoices[trackIdx]);break;
      case InstrumentType::SegaPSG:
      case InstrumentType::GBPulse:
      case InstrumentType::GBNoise:
        applyEvent(state->simpleChipVoices[trackIdx]);break;
      case InstrumentType::GenesisFM:
      case InstrumentType::ArcadeFM:
        applyEvent(state->fourOpVoices[trackIdx]);break;
      case InstrumentType::OPL2:
      case InstrumentType::OPL3:
        applyEvent(state->oplVoices[trackIdx]);break;
      case InstrumentType::DX7:
        applyEvent(state->dx7Voices[trackIdx]);break;
      case InstrumentType::OPLL:
      case InstrumentType::VRC7:
        applyEvent(state->opllVoices[trackIdx]);
        break;
      case InstrumentType::Monk:
        applyEvent(state->monkVoices[trackIdx]);
        break;
      case InstrumentType::MME:
        applyEvent(state->mmeVoices[trackIdx]);
        break;
      case InstrumentType::Sintered:
        applyEvent(state->sinteredVoices[trackIdx]);
        break;
      case InstrumentType::Bass808:
        // Defense in depth: skip when the pool was never installed (e.g. a
        // voice missing from chipnomadInitChips' sync list) instead of
        // dereferencing NULL.
        if (!state->bass808Voices[trackIdx][0]) break;
        applyEvent(state->bass808Voices[trackIdx]);
        break;
      case InstrumentType::Clap: {
        ClapRuntime* runtime = state->audioCommands->clapInstrumentRuntime(
          trackIdx, track->note.instrument);
        if (!runtime) break;
        if (track->note.noteReleased || track->note.noteKilled) {
          for (int key = 0; key < 128; ++key) {
            if (!runtime->activeNotes[key]) continue;
            chipnomad::clap_host::Event event{};
            event.type = chipnomad::clap_host::Event::Type::note_off;
            event.key = (uint8_t)key;
            event.velocity = 0;
            runtime->queueEvent(event);
            runtime->activeNotes[key] = 0;
          }
        }
        if (track->note.noteTriggered && !track->note.noteKilled) {
          int volume = clampInt(track->note.volume + track->note.volumeOffset,
            0, PHRASE_VOLUME_MAX);
          int velocity = volume * 127 / PHRASE_VOLUME_MAX;
          if (trackIdx >= PROJECT_MAX_TRACKS)
            velocity = velocity * track->note.volume1 / 255;
          for (int slot = 0; slot < track->chordVoiceCount; ++slot) {
            const int key = clampInt(12 + track->chordPitchFinal[slot], 0, 127);
            chipnomad::clap_host::Event event{};
            event.type = chipnomad::clap_host::Event::Type::note_on;
            event.key = (uint8_t)key;
            event.velocity = (uint8_t)velocity;
            if (runtime->queueEvent(event)) runtime->activeNotes[key] = 1;
          }
        }
        break;
      }
      case InstrumentType::Midi: {
        // No voice object: send real MIDI Note On/Off instead, through the
        // router (see midi/midi_router.h), which tracks the active note per
        // slot - so a pitch slide between trigger and release can't turn it
        // into a stuck note - and the Program/Bank "already sent" cache.
        InstrumentMidi* midiParams = &project->instruments[track->note.instrument].chip.midi;
        uint8_t channel = midiParams->channel & 0x0f;
        if (track->note.noteTriggered) {
          midiRouterEmitProgramBank(state->midiRouter, channel, midiParams->program, midiParams->bankHigh, midiParams->bankLow, dueMicros);
        }
        for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) {
          int endSlot = track->note.noteKilled || track->note.noteReleased;
          if (endSlot) midiRouterEmitNoteOff(state->midiRouter, trackIdx, slot, dueMicros);
          if (track->note.noteTriggered && slot < track->chordVoiceCount) {
            int midiNote = 12 + track->chordPitchFinal[slot] +
              (track->note.fineOffset >= 0 ? track->note.fineOffset + 50 : track->note.fineOffset - 50) / 100;
            if (midiNote < 0) midiNote = 0;
            if (midiNote > 127) midiNote = 127;
            int volume = clampInt(track->note.volume + track->note.volumeOffset, 0, PHRASE_VOLUME_MAX);
            int velocity = volume * project->instruments[track->note.instrument].volume / 255;
            velocity = velocity * (track->note.layerGainActive ? track->note.volume1 : 255) / 255;
            const auto& length = track->note.fx[fxMLN];
            const auto& legato = track->note.fx[fxMLG];
            int lengthTicks = length.isOn ? length.fxValue :
              midiParams->noteLength == EMPTY_VALUE_16 ? -1 : midiParams->noteLength;
            midiRouterEmitNoteOnFX(state->midiRouter, trackIdx, slot, channel, (uint8_t)midiNote,
                                  (uint8_t)velocity, lengthTicks, legato.isOn, dueMicros);
          }
        }
        if (track->note.noteTriggered)
          for (int slot = track->chordVoiceCount; slot < CHORD_MAX_VOICES; ++slot)
            midiRouterReleaseUnusedSlot(state->midiRouter, trackIdx, slot, dueMicros);
        break;
      }
      default: break;
    }
    track->note.noteTriggered = track->note.noteReleased = track->note.noteKilled = 0;
  }
  if (state->dx7Parts[0]) limitDX7Voices(state->dx7Parts, voiceOwnerLimit(state));
}

// InstrumentType::Midi keeps no voice object of its own (see
// applyVoiceEvents above), so unlike every other instrument type it can't
// naturally decay through its own release stage: an active note left
// without an explicit Note Off stays stuck on the external device. The
// router tracks "still sounding" independently of PlaybackTrackState, so it
// survives a hard track reset (e.g. Stop) that clears noteTriggered/
// noteReleased before applyVoiceEvents ever sees them - see
// midi/midi_router.h's midiRouterPanic for the actual sweep.
void chipnomadMidiPanic(ChipNomadState* state) {
  if (!state) return;
  midiRouterPanic(state->midiRouter);
}

void chipnomadCollectSoundbanks(ChipNomadState* state) {
  if (!state) return;
  soundbank::collect([&](uint32_t h) {
    for (const Project* p : {&state->project, &state->audioProject})
      for (const auto& i : p->instruments)
        if (i.type == InstrumentType::SoundFont && i.chip.soundfont.prepared == h) return true;
    if (state->audioCommands->hasSoundbank(h)) return true;
    for (int t = 0; t < VOICE_OWNER_COUNT; ++t)
      for (int v = 0; v < CHORD_MAX_VOICES; ++v)
        if (state->soundbankVoices[t][v] && state->soundbankVoices[t][v]->active() && state->soundbankVoices[t][v]->handle() == h)
          return true;
    return false;
  });
}
static void updateSoundbankVoices(ChipNomadState* state) {
  if (!state->soundbankVoices[0][0]) return;
  auto* project = &state->audioProject;
  auto* playback = &state->playbackState;
  for (int t = 0; t < voiceOwnerLimit(state); ++t) {
    if (!voiceOwnerValid(state, t)) continue;
    auto* track = voiceOwnerState(state, t);
    auto voices = state->soundbankVoices[t];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 ||
        project->instruments[track->note.instrument].type != InstrumentType::SoundFont) {
      for (int v = 0; v < CHORD_MAX_VOICES; ++v) voices[v]->kill();
      continue;
    }
    auto* instrument = &project->instruments[track->note.instrument];
    const auto controls = soundbankFXControls(instrument->chip.soundfont.controls, track->note.fx);
    float gain = (track->note.fx[fxFVL].isOn ? track->note.fx[fxFVL].fxValue : instrument->volume)
      * playbackVolumeGain(playback, track) / 255.f;
    if (track->note.layerGainActive) gain *= track->note.volume1 / 255.f;
    int pitch = 0;
    for (int m = 0; m < 4; ++m) {
      auto& mod = track->note.modulation[m];
      if (!mod.modulation) continue;
      if (mod.modulation->destination == 1) {
        auto value = playbackModScaleToRange(mod.outValue, 255);
        gain = modulationIsAdditive(mod.modulation->type) ? gain + value / 255.f : value / 255.f;
      } else if (mod.modulation->destination == 2)
        pitch += playbackModScaleToRange(mod.outValue, 1200);
    }
    for (int v = 0; v < track->chordVoiceCount; ++v) {
      int note = track->chordPitchFinal[v];
      int cents = note == EMPTY_VALUE_8 ? 6000
                                        : (project->linearPitch ? project->pitchTable.values[note]
                                                                : (note + 12) * 100) +
                                              track->note.fineOffset + pitch;
      int velocity = std::clamp(int(track->note.volume) * 127 / PHRASE_VOLUME_MAX, 0, 127);
      voices[v]->configure(instrument->chip.soundfont.prepared, cents,
                           gain / std::max(1, int(track->chordVoiceCount)), velocity, 20000,
                           controls);
    }
  }
}

// Records what a track plays for the controls its instrument page shows
// as bars: positions along each bar (00-FF), sources in page order, then
// the filter's cutoff and resonance (-1 for none).
static void recordLiveControls(PlaybackTrackState* track, std::initializer_list<int> sources,
                               int cutoff = -1, int resonance = -1) {
  track->liveInstrument = track->note.instrument;
  int control = liveSource1;
  for (int value : sources)
    if (control <= liveSource10) track->liveControls[control++] = (uint8_t)clampInt(value, 0, 255);
  if (cutoff >= 0) track->liveControls[liveCutoff] = (uint8_t)clampInt(cutoff, 0, 255);
  if (resonance >= 0) track->liveControls[liveResonance] = (uint8_t)clampInt(resonance, 0, 255);
}

static void updateAudioInputVoices(ChipNomadState* state) {
  if (!state->audioInputVoices[0][0]) return;
  for (int t = 0; t < voiceOwnerLimit(state); ++t) {
    if (!voiceOwnerValid(state, t)) continue;
    auto* track = voiceOwnerState(state, t);
    auto** voices = state->audioInputVoices[t];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 ||
        state->audioProject.instruments[track->note.instrument].type != InstrumentType::AudioIn) {
      for (int v = 0; v < CHORD_MAX_VOICES; ++v) voices[v]->kill();
      continue;
    }
    auto* instrument = &state->audioProject.instruments[track->note.instrument];
    auto p = instrument->chip.audioIn;
    float gain = phraseGain(&state->playbackState, track, instrument);
    int cutoff = track->note.fx[fxSCF].isOn ? instrumentFXCutoff(track->note.fx[fxSCF].fxValue) : p.filterCutoffHz;
    int resonance = track->note.fx[fxSRS].isOn ? track->note.fx[fxSRS].fxValue : p.filterResonance;
    for (auto& mod : track->note.modulation) {
      if (!mod.modulation) continue;
      if (mod.modulation->destination == 1) {
        float volume = playbackModScaleToRange(mod.outValue, 255) / 255.0f;
        gain = modulationIsAdditive(mod.modulation->type) ? gain + volume : volume;
      }
      else if (mod.modulation->destination == 2) cutoff = playbackModulateCutoff(cutoff, &mod);
      else if (mod.modulation->destination == 3) resonance += playbackModScaleToRange(mod.outValue, 255);
    }
    int attack = track->note.fx[fxEAT].isOn ? track->note.fx[fxEAT].fxValue : p.attack;
    int decay = track->note.fx[fxEDC].isOn ? track->note.fx[fxEDC].fxValue : p.decay;
    int sustain = track->note.fx[fxESU].isOn ? track->note.fx[fxESU].fxValue : p.sustain;
    int release = track->note.fx[fxERL].isOn ? track->note.fx[fxERL].fxValue : p.release;
    int shape = track->note.fx[fxESH].isOn ? track->note.fx[fxESH].fxValue : p.envelopeShape;
    int unusedDecay = 0, unusedColor = 0;
    applyVoicePostModulations(track, InstrumentType::AudioIn, &attack, &decay, &sustain,
      &release, &shape, &unusedDecay, &unusedColor);
    p.attack = attack; p.decay = decay; p.sustain = sustain; p.release = release; p.envelopeShape = shape;
    p.filterCutoffHz = clampInt(cutoff, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ);
    p.filterResonance = clampInt(resonance, 0, 255);
    for (int v = 0; v < track->chordVoiceCount; ++v)
      voices[v]->configure(p, gain / track->chordVoiceCount);
  }
}

// Both the voice and Age must use the final slice, including SLI/RNS.
// RNS was picked in readPhraseRowDirect and must never be rolled again.
static uint8_t sampleRegion(const PlaybackTrackState& track,int slot,uint8_t count) {
  if (!count) return 0;
  if (track.note.fx[fxRNS].isOn) return track.rnsSlice;
  const auto& sli=track.note.fx[fxSLI];
  if (sli.isOn && sli.fxValue>=1) return (sli.fxValue-1)%count;
  auto pitch=track.chordPitchFinal[slot];
  if (pitch==EMPTY_VALUE_8) pitch=track.note.pitchFinal;
  if (pitch==EMPTY_VALUE_8) pitch=track.chordPitchFinal[0];
  return pitch==EMPTY_VALUE_8 ? 0:pitch%count;
}

// Inspect the sequencer's resolved hit. Do not rank Activity a second time,
// infer an attack from a non-empty row, or count a deferred launch twice.
static bool interactionHit(Project& project,const PlaybackTrackState& track,int t) {
  const int id=soundingPhrase(project,track,t);
  if (id<0 || track.midiPending || track.mode==PlaybackMode::none || track.chordVoiceCount!=1 ||
      track.note.layerGainActive || track.euclidean.active || !track.note.volume) return false;
  const auto& row=track.liveFill ? track.filledRow:project.phrases[id].rows[track.liveStep];
  if (row.instrument!=track.note.instrument || !evolveStartEligible(project,row)) return false;
  for (auto table:{track.note.instrumentTable.tableIdx,track.note.auxTable.tableIdx})
    if (table!=EMPTY_VALUE_8 && !tableIsEmpty(&project,table)) return false;
  for (int i=0;i<fxTotalCount;++i) if (track.note.fx[i].isOn && i!=fxSLI) return false;
  const auto& slice=track.note.fx[fxSLI];
  if (!slice.isOn || !slice.fxValue) return true;
  for (auto fx:row.fx) if (fx.command==fxSLI && fx.value==slice.fxValue) return true;
  return false;
}

static bool sequencedInteractionHit(ChipNomadState* state,int t) {
  const auto& playback=state->playbackState;
  const auto& track=playback.tracks[t];
  return (playback.trackEnabled[t] || state->stemInteractionSource==t+1) &&
    track.note.noteTriggered && !track.note.noteKilled && !track.midiHeld && !track.sliceBypass &&
    track.mode!=PlaybackMode::phraseRow && track.mode!=PlaybackMode::stopped &&
    interactionHit(state->audioProject,track,t);
}

bool playbackInteractionRest(ChipNomadState* state,int t,const InteractionPending& pending) {
  auto& project=state->audioProject;
  auto& interaction=state->audioCommands->interaction;
  const int src=interaction.effective(project.grooveSettings,t).source-1;
  const auto& tracks=state->playbackState.tracks;
  if (src<0 || src>=project.tracksCount) return false;
  const auto& from=tracks[src];
  const bool hit=sequencedInteractionHit(state,src);
  const float gain=hit && from.liveFill ? from.filledRow.sourceTrim():
    hit ? state->audioCommands->evolve.sourceGain(
    project,state->playbackState,src,soundingPhrase(project,from,src),from.liveStep):1.f;
  return interaction.rests(project,t,pending.phrase,pending.sourceStep,tracks[t].drift.delay,
                           pending.protect,from.drift.delay,hit ? from.note.volume:0,gain);
}

static void updateSampleVoices(ChipNomadState* state, int scheduledOwner, bool transportTick) {
  if (!state->sampleVoices[0][0]) return;
  Project* project = &state->audioProject;
  PlaybackState* playback = &state->playbackState;
  auto& interaction=state->audioCommands->interaction;
  const int endOwner=scheduledOwner<0 ? voiceOwnerLimit(state):scheduledOwner+1;
  for (int trackIdx=std::max(0,scheduledOwner);trackIdx<endOwner;++trackIdx) {
    if (!voiceOwnerValid(state, trackIdx)) continue;
    PlaybackTrackState* track = voiceOwnerState(state, trackIdx);
    SampleVoice** voices = state->sampleVoices[trackIdx];
    if (scheduledOwner<0 && (transportTick || !track->drift.delay))
      state->audioCommands->evolve.cancelStart(trackIdx);
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 ||
        project->instruments[track->note.instrument].type != InstrumentType::Sample) {
      for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) voices[slot]->kill();
      continue;
    }

    InstrumentSample* sample = &project->instruments[track->note.instrument].chip.sample;
    const uint8_t sliceCount=!track->sliceBypass && sampleActsAsSliced(sample)
      ? sampleDecodeSliceCount(sample->slice):0;
    // Stage once on the sequencer tick, before the optional delayed render.
    // Mid-tick MIDI, project refreshes and previews never consume the history.
    if (track->note.noteTriggered && scheduledOwner<0 && (transportTick || !track->drift.delay)) {
      const bool sequenced=transportTick && trackIdx<PROJECT_MAX_TRACKS &&
        !track->note.noteKilled && !track->midiHeld && !track->sliceBypass &&
        track->mode!=PlaybackMode::phraseRow && track->mode!=PlaybackMode::stopped;
      const auto multiplier=sequenced ?
        state->audioCommands->evolve.attack(*project,trackIdx,*track,*playback,sampleRegion(*track,0,sliceCount)):EvolveMemory::AttackGain{};
      if (sequenced)
        state->audioCommands->evolve.print.stage(trackIdx,track->liveGrid,multiplier.voice,multiplier.source);
      if (sequenced && interaction.listens(trackIdx) && sequencedInteractionHit(state,trackIdx))
        interaction.collect(trackIdx,track->drift.delay,track->note.volume,multiplier.voice,multiplier.source);
      for (int slot=0;slot<track->chordVoiceCount;++slot) {
        voices[slot]->stageAge(0.f);
        voices[slot]->stageEvolve(multiplier.voice);
      }
    }
    if (transportTick && trackIdx<PROJECT_MAX_TRACKS &&
        !track->note.noteKilled && !track->midiHeld && !track->sliceBypass &&
        track->mode!=PlaybackMode::phraseRow && track->mode!=PlaybackMode::stopped &&
        sample->data && sample->frameCount) {
      auto& memory=state->audioCommands->sampleAge;
      const int id=track->note.instrument;
      const auto& held=project->instruments[id].ageFreeze;
      const auto& age=sample->age;
      const bool frozen=held.active(*sample);
      uint8_t regions[CHORD_MAX_VOICES]{};
      float wear[CHORD_MAX_VOICES]{};
      for (int slot=0;slot<track->chordVoiceCount;++slot) {
        const bool attack=track->note.noteTriggered;
        if (!attack && (!age.timed || !age.amount)) continue;
        // A held voice retains the region selected at note-on, even under pitch FX.
        const int region=attack ? state->audioCommands->evolve.ageSlice(
          trackIdx,*sample,sampleRegion(*track,slot,sliceCount)):voices[slot]->ageRegion(sample);
        if (unsigned(region)>=PROJECT_SAMPLE_MAX_SLICES || (attack && !track->note.volume)) continue;
        regions[slot]=uint8_t(region);
        const auto saved=held.hit[trackIdx][region];
        const bool startClock=age.timed && age.amount && !frozen && !memory.started(trackIdx,id,region);
        int first=0;
        while (first<slot && regions[first]!=region) ++first;
        if (frozen) wear[slot]=SampleAgeFreeze::wear(saved);
        else if (age.amount && age.timed) {
          wear[slot]=(attack || startClock) ? memory.timeHit(trackIdx,id,region,age)
            :memory.timeWear(trackIdx,id,region,age);
        } else if (age.amount && attack) {
          wear[slot]=first<slot ? wear[first]:memory.hit(trackIdx,id,region,track->note.volume,
            age.recovery,track->drift.delay,track->drift.tickFrames);
        }
        const uint32_t key=frozen ? SampleAgeFreeze::key(saved,trackIdx,id,region):
          memory.phaseKey(trackIdx,id,region);
        if (attack) voices[slot]->stageAge(wear[slot],key,region);
        else voices[slot]->moveAge(wear[slot]);
        if (!slot && age.amount && (attack || startClock))
          memory.last[trackIdx]={uint8_t(id+1),uint8_t(sliceCount ? region+1:0),
            uint8_t(wear[slot]*100.f+.5f),wear[slot],key,sample->data,
            SampleAgeFreeze::identify(*sample),held.reset};
      }
    }
    if (trackIdx<PROJECT_MAX_TRACKS && track->drift.delay>0 && scheduledOwner<0) {
      if (!track->midiHeld && !track->note.noteKilled && !track->note.noteReleased) {
        voices[0]->prepareDelay(sample);
        continue;
      }
      track->drift.delay=0;
    }
    int pitchCents = sample->pitch * 100 + sample->fineTune + track->note.fineOffset;
    int speedPercent = sample->speedPercent;
    int loopMode = sample->loopMode;
    uint8_t start = sample->start;
    uint8_t end = sample->end;
    int cutoff = sample->filterCutoffHz;
    int resonance = sample->filterResonance;
    int attack = sample->attack, decay = sample->decay, sustain = sample->sustain;
    int release = sample->release, shape = sample->envelopeShape;
    int triggerDecay = decay, triggerColor = sustain;
    if (!sliceCount && !track->sliceBypass && track->chordPitchFinal[0] != EMPTY_VALUE_8) {
      int rootNote = project->pitchTable.octaveSize * 4;
      if (rootNote >= project->pitchTable.length) rootNote = 0;
      int noteCents = project->linearPitch
        ? project->pitchTable.values[track->chordPitchFinal[0]]
        : track->chordPitchFinal[0] * 100;
      int rootCents = project->linearPitch
        ? project->pitchTable.values[rootNote]
        : rootNote * 100;
      pitchCents += noteCents - rootCents;
    }
    float gain = phraseGain(playback, track, &project->instruments[track->note.instrument]);
    if (track->note.fx[fxSPT].isOn) pitchCents = (int8_t)track->note.fx[fxSPT].fxValue * 100 + track->note.fineOffset;
    if (track->note.fx[fxSST].isOn) start = track->note.fx[fxSST].fxValue;
    if (track->note.fx[fxSEN].isOn) end = track->note.fx[fxSEN].fxValue;
    if (track->note.fx[fxSVL].isOn) gain = track->note.fx[fxSVL].fxValue * track->note.volume / (255.0f * PHRASE_VOLUME_MAX);
    if (track->note.fx[fxSCF].isOn) cutoff = instrumentFXCutoff(track->note.fx[fxSCF].fxValue);
    if (track->note.fx[fxSRS].isOn) resonance = track->note.fx[fxSRS].fxValue;
    if (track->note.fx[fxSSP].isOn) speedPercent = track->note.fx[fxSSP].fxValue * 500 / 255;
    // SPL playback modes: 00 forward, 01 reverse, 02 loop, 03 ping-pong,
    // 04 loop with X-fade, 05 ping-pong with X-fade. Values 02-05 WRITE
    // THROUGH to the instrument's loop mode: the instrument view parameter
    // is the central source of truth for the looping behaviour, so the lane
    // FX changes it while the tracker proceeds with the sequence (the view
    // follows along). 00/01 keep the legacy local override - the sample
    // settings preview relies on forcing SPL 00 for one-shot playback and
    // must not clobber the instrument's loop mode.
    uint8_t forceReverse = 0;
    uint8_t xfade = 0;
    if (track->note.fx[fxSLP].isOn) {
      uint8_t playbackMode = track->note.fx[fxSLP].fxValue;
      if (playbackMode >= 2) {
        // 02-05: write the mapped mode into the instrument. The X-fade flag
        // comes from the SPL value itself, not the mod-routed loopMode:
        // destination 6 only shifts the wrap mode, it never turns the
        // crossfade on.
        // 02->1 Loop, 03->3 Ping, 04->2 Loop X, 05->4 Ping X
        uint8_t mapped = playbackMode == 3 ? 3 : playbackMode == 4 ? 2 : playbackMode - 1;
        if (sample->loopMode != mapped) sample->loopMode = mapped;
        loopMode = mapped;
      } else {
        forceReverse = playbackMode == 1 ? 1 : 0;
        loopMode = 0;
      }
    }
    for (int i = 0; i < 4; i++) {
      PlaybackModState* mod = &track->note.modulation[i];
      if (!mod->modulation) continue;
      int value = playbackModScaleToRange(mod->outValue, 255);
      switch (mod->modulation->destination) {
        case 1:
          gain = mod->modulation->type == ModulationType::Audio
            ? gain + value / 255.0f : gain * value / 255.0f;
          break;
        case 2:
          pitchCents += playbackModScaleToRange(mod->outValue, 1200);
          break;
        case 3:
          start = clampInt(start + value, 0, 255);
          break;
        case 4:
          end = clampInt(end + value, 0, 255);
          break;
        case 5:
          speedPercent += playbackModScaleToRange(mod->outValue, 500);
          break;
        case 6:
          loopMode += playbackModScaleToRange(mod->outValue, 4);
          break;
        case 7:
          cutoff = playbackModulateCutoff(cutoff, mod);
          break;
        case 8:
          resonance += value;
          break;
      }
    }
    speedPercent = clampInt(speedPercent, 0, 500);
    loopMode = clampInt(loopMode, 0, 4);
    start = clampInt(start, 0, 255);
    end = clampInt(end, 0, 255);
    cutoff = clampInt(cutoff, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ);
    resonance = clampInt(resonance, 0, 255);
    recordLiveControls(track, {controlFromRange(speedPercent, 500)}, filterControlFromCutoff((float)cutoff), resonance);
    if (track->note.fx[fxEAT].isOn) attack = track->note.fx[fxEAT].fxValue;
    if (track->note.fx[fxEDC].isOn) decay = track->note.fx[fxEDC].fxValue;
    if (track->note.fx[fxESU].isOn) sustain = track->note.fx[fxESU].fxValue;
    if (track->note.fx[fxERL].isOn) release = track->note.fx[fxERL].fxValue;
    if (track->note.fx[fxESH].isOn) shape = track->note.fx[fxESH].fxValue;
    // LST shifts the loop start marker relative to its current position;
    // the accumulated signed offset persists until the next note trigger.
    // Without an active loop the marker is ignored by the voice anyway.
    uint8_t effectiveLoopStart = sample->loopStart;
    if (track->note.fx[fxLST].isOn) {
      effectiveLoopStart = (uint8_t)clampInt((int)sample->loopStart + track->note.fx[fxLST].acc, 0, 255);
    }
    applyVoicePostModulations(track, InstrumentType::Sample, &attack, &decay, &sustain, &release,
                              &shape, &triggerDecay, &triggerColor);
    for (int slot = 0; slot < track->chordVoiceCount; ++slot) {
      int voicePitchCents = pitchCents;
      const auto voiceSliceIndex=sampleRegion(*track,slot,sliceCount);
      if (!sliceCount && track->chordPitchFinal[slot] != EMPTY_VALUE_8) {
        int noteCents = project->linearPitch ? project->pitchTable.values[track->chordPitchFinal[slot]]
          : track->chordPitchFinal[slot] * 100;
        int rootCents = project->linearPitch ? project->pitchTable.values[track->chordPitchFinal[0]]
          : track->chordPitchFinal[0] * 100;
        // A sliced sample keeps its root slice; CRD still supplies voice intervals.
        voicePitchCents += noteCents - rootCents;
      }
      voices[slot]->configure(sample, (float)voicePitchCents, gain / track->chordVoiceCount, (float)speedPercent, start, end, (uint8_t)loopMode,
                              (uint16_t)cutoff, (uint8_t)resonance, attack, decay, sustain, release, shape,
                              sliceCount, voiceSliceIndex, sample->stretchMode, project->tickRate,
                              sample->speedAlgorithm, forceReverse, effectiveLoopStart, xfade,
                              track->note.fx[fxSCF].isOn || track->note.fx[fxSRS].isOn);
    }
  }
  // All tracks have staged their own Evolve and Age. No voice has started
  // yet. Only replace the pending gain, never the level of a sounding tail.
  if (transportTick) interaction.finish(project->grooveSettings,[&](int t,float gain) {
    state->sampleVoices[t][0]->stageEvolve(gain);
  });
}

static void updateSCWFVoices(ChipNomadState* state) {
  if (!state->scwfVoices[0][0]) return;
  Project* project = &state->audioProject;
  PlaybackState* playback = &state->playbackState;
  for (int trackIdx = 0; trackIdx < voiceOwnerLimit(state); ++trackIdx) {
    if (!voiceOwnerValid(state, trackIdx)) continue;
    PlaybackTrackState* track = voiceOwnerState(state, trackIdx);
    SCWFVoice** voices = state->scwfVoices[trackIdx];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 ||
        (project->instruments[track->note.instrument].type != InstrumentType::SCWF &&
         project->instruments[track->note.instrument].type != InstrumentType::BYOWTBL)) {
      for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) voices[slot]->kill();
      continue;
    }
    Instrument* instrument = &project->instruments[track->note.instrument];
    InstrumentSCWF* scwf = &instrument->chip.scwf;
    InstrumentBYOWTBL* byowtbl = &instrument->chip.byowtbl;
    int detune = scwf->detune;
    int mix = scwf->mix;
    int cutoff = scwf->filterCutoffHz;
    int resonance = scwf->filterResonance;
    int attack = scwf->attack, decay = scwf->decay, sustain = scwf->sustain;
    int release = scwf->release, shape = scwf->envelopeShape;
    int triggerDecay = decay, triggerColor = sustain;
    uint8_t frameIndex[2] = {byowtbl->frameIndex[0], byowtbl->frameIndex[1]};
    int pitchModulation = 0;
    float gain = phraseGain(playback, track, instrument);
    detune = slewEngineFX(track, fxSDT,
      track->note.fx[fxSDT].isOn ? track->note.fx[fxSDT].fxValue : detune);
    mix = slewEngineFX(track, fxSMX,
      track->note.fx[fxSMX].isOn ? track->note.fx[fxSMX].fxValue : mix);
    cutoff = instrumentFXCutoff(slewEngineFX(track, fxSCF2,
      track->note.fx[fxSCF2].isOn ? track->note.fx[fxSCF2].fxValue : filterControlFromCutoff(cutoff)));
    resonance = slewEngineFX(track, fxSRS2,
      track->note.fx[fxSRS2].isOn ? track->note.fx[fxSRS2].fxValue : resonance);
    if (instrument->type == InstrumentType::BYOWTBL) {
      frameIndex[0] = (uint8_t)slewEngineFX(track, fxBIA,
        track->note.fx[fxBIA].isOn ? track->note.fx[fxBIA].fxValue : frameIndex[0]);
      frameIndex[1] = (uint8_t)slewEngineFX(track, fxBIB,
        track->note.fx[fxBIB].isOn ? track->note.fx[fxBIB].fxValue : frameIndex[1]);
    }
    for (int i = 0; i < 4; ++i) {
      PlaybackModState* mod = &track->note.modulation[i];
      if (!mod->modulation) continue;
      int value = playbackModScaleToRange(mod->outValue, 255);
      switch (mod->modulation->destination) {
        case 1: gain = modulationIsAdditive(mod->modulation->type) ? gain + value / 255.0f : value * track->note.volume / (255.0f * PHRASE_VOLUME_MAX); break;
        case 2: pitchModulation += playbackModScaleToRange(mod->outValue, 1200); break;
        case 3: detune += value; break;
        case 4: mix += value; break;
        case 5:
          if (instrument->type == InstrumentType::BYOWTBL) frameIndex[0] = (uint8_t)clampInt(frameIndex[0] + value, 0, 255);
          else cutoff = playbackModulateCutoff(cutoff, mod);
          break;
        case 6:
          if (instrument->type == InstrumentType::BYOWTBL) frameIndex[1] = (uint8_t)clampInt(frameIndex[1] + value, 0, 255);
          else resonance += value;
          break;
        case 7: cutoff = playbackModulateCutoff(cutoff, mod); break;
        case 8: resonance += value; break;
      }
    }
    detune = clampInt(detune, 0, SCWF_DETUNE_MAX);
    mix = clampInt(mix, 0, 255);
    cutoff = clampInt(cutoff, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ);
    resonance = clampInt(resonance, 0, 255);
    if (instrument->type == InstrumentType::BYOWTBL)
      recordLiveControls(track, {frameIndex[0], frameIndex[1], detune * 255 / SCWF_DETUNE_MAX, mix},
                         filterControlFromCutoff((float)cutoff), resonance);
    else
      recordLiveControls(track, {detune * 255 / SCWF_DETUNE_MAX, mix}, filterControlFromCutoff((float)cutoff), resonance);
    if (track->note.fx[fxEAT].isOn) attack = track->note.fx[fxEAT].fxValue;
    if (track->note.fx[fxEDC].isOn) decay = track->note.fx[fxEDC].fxValue;
    if (track->note.fx[fxESU].isOn) sustain = track->note.fx[fxESU].fxValue;
    if (track->note.fx[fxERL].isOn) release = track->note.fx[fxERL].fxValue;
    if (track->note.fx[fxESH].isOn) shape = track->note.fx[fxESH].fxValue;
    applyVoicePostModulations(track, instrument->type, &attack, &decay, &sustain, &release,
                              &shape, &triggerDecay, &triggerColor);
    for (int slot = 0; slot < track->chordVoiceCount; ++slot) {
      uint8_t pitch = track->chordPitchFinal[slot];
      int cents = pitch == EMPTY_VALUE_8 ? 6000 :
        (project->linearPitch ? project->pitchTable.values[pitch] : (pitch + 12) * 100) +
        track->note.fineOffset + pitchModulation;
      voices[slot]->configure(scwf, (float)cents, gain / track->chordVoiceCount, scwfDetuneCents((uint8_t)detune), (uint8_t)mix,
                              (uint16_t)cutoff, (uint8_t)resonance,
                              instrument->type == InstrumentType::BYOWTBL ? byowtbl->frameSize : NULL,
                              instrument->type == InstrumentType::BYOWTBL ? frameIndex : NULL,
                              attack, decay, sustain, release, shape);
    }
  }
}

static void updateAChChidVoices(ChipNomadState* state) {
  if (!state->achchidVoices[0][0]) return;
  Project* project = &state->audioProject;
  PlaybackState* playback = &state->playbackState;
  for (int trackIdx = 0; trackIdx < voiceOwnerLimit(state); ++trackIdx) {
    if (!voiceOwnerValid(state, trackIdx)) continue;
    PlaybackTrackState* track = voiceOwnerState(state, trackIdx);
    AChChidVoice** voices = state->achchidVoices[trackIdx];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 ||
        project->instruments[track->note.instrument].type != InstrumentType::AChChid) {
      for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) voices[slot]->kill();
      continue;
    }
    InstrumentAChChid* a = &project->instruments[track->note.instrument].chip.achchid;
    int cutoff = a->cutoff, resonance = a->resonance, envMod = a->envMod;
    int decay = a->decay, accent = a->accent;
    int timbre = a->timbre, color = a->color;
    int fine = a->fineTune + track->note.fineOffset;
    float gain = phraseGain(playback, track, &project->instruments[track->note.instrument]);
    if (track->note.fx[fxACF].isOn) cutoff = instrumentFXCutoff(track->note.fx[fxACF].fxValue);
    if (track->note.fx[fxARS].isOn) resonance = track->note.fx[fxARS].fxValue * 100 / 255;
    if (track->note.fx[fxAEM].isOn) envMod = track->note.fx[fxAEM].fxValue * 100 / 255;
    if (track->note.fx[fxADC].isOn) decay = 200 + track->note.fx[fxADC].fxValue * 1800 / 255;
    if (track->note.fx[fxAAC].isOn) accent = track->note.fx[fxAAC].fxValue * 100 / 255;
    if (a->wave == AChChidWave::braids) {
      timbre = slewEngineFX(track, fxATM, track->note.fx[fxATM].isOn ? track->note.fx[fxATM].fxValue : timbre / 129) * 129;
      color = slewEngineFX(track, fxACL, track->note.fx[fxACL].isOn ? track->note.fx[fxACL].fxValue : color / 129) * 129;
    }
    for (int i = 0; i < 4; ++i) {
      PlaybackModState* mod = &track->note.modulation[i];
      if (!mod->modulation) continue;
      switch (mod->modulation->destination) {
        case 1: { int value = playbackModScaleToRange(mod->outValue, 255); gain = modulationIsAdditive(mod->modulation->type) ? gain + value / 255.0f : value / 255.0f; break; }
        case 2: fine += playbackModScaleToRange(mod->outValue, 1200); break;
        case 3: cutoff = playbackModulateCutoff(cutoff, mod); break;
        case 4: resonance += playbackModScaleToRange(mod->outValue, 100); break;
        case 5: envMod += playbackModScaleToRange(mod->outValue, 100); break;
        case 6: decay += playbackModScaleToRange(mod->outValue, 1800); break;
        case 7: accent += playbackModScaleToRange(mod->outValue, 100); break;
        case 8: if (a->wave == AChChidWave::braids) timbre += playbackModScaleToRange(mod->outValue, 32767); break;
        case 9: if (a->wave == AChChidWave::braids) color += playbackModScaleToRange(mod->outValue, 32767); break;
      }
    }
    recordLiveControls(track, {controlFromRange(clampInt(timbre, 0, 32767), 32767), controlFromRange(clampInt(color, 0, 32767), 32767),
                               a->saturation, controlFromRange(clampInt(envMod, 0, 100), 100),
                               controlFromLogRange(clampInt(decay, 200, 2000), 200, 2000), controlFromRange(clampInt(accent, 0, 100), 100)},
                       controlFromLogRange(clampInt(cutoff, 200, FILTER_CUTOFF_MAX_HZ), 200, FILTER_CUTOFF_MAX_HZ),
                       controlFromRange(clampInt(resonance, 0, 100), 100));
    for (int slot = 0; slot < track->chordVoiceCount; ++slot)
      voices[slot]->configure((uint8_t)a->wave,
        (int16_t)clampInt(fine, -32768, 32767),
        a->model, (uint16_t)clampInt(timbre, 0, 32767), (uint16_t)clampInt(color, 0, 32767), a->saturation, a->sidShape, a->sidPulseWidth,
        (uint16_t)clampInt(cutoff, 200, FILTER_CUTOFF_MAX_HZ), (uint8_t)clampInt(resonance, 0, 100),
        (uint8_t)clampInt(envMod, 0, 100), (uint16_t)clampInt(decay, 200, 2000),
        (uint8_t)clampInt(accent, 0, 100), (gain < 0.0f ? 0.0f : gain) / track->chordVoiceCount);
  }
}

static void updateDrumSynthVoices(ChipNomadState* state) {
  if (!state->drumSynthVoices[0][0]) return;
  Project* project = &state->audioProject;
  PlaybackState* playback = &state->playbackState;
  for (int trackIdx = 0; trackIdx < voiceOwnerLimit(state); ++trackIdx) {
    if (!voiceOwnerValid(state, trackIdx)) continue;
    PlaybackTrackState* track = voiceOwnerState(state, trackIdx);
    DrumSynthVoice** voices = state->drumSynthVoices[trackIdx];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 ||
        (project->instruments[track->note.instrument].type != InstrumentType::DrumSynth &&
         project->instruments[track->note.instrument].type != InstrumentType::DigiSophie)) {
      for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) voices[slot]->kill();
      continue;
    }
    InstrumentDrumSynth* d = &project->instruments[track->note.instrument].chip.drumSynth;
    const bool sophie = project->instruments[track->note.instrument].type == InstrumentType::DigiSophie;
    int engine = (int)d->engine, decay = d->decay, tone = d->tone, sweep = d->sweep;
    int noise = d->noise, fm = d->fm, drive = d->drive;
    int cutoff = d->filterCutoffHz, resonance = d->filterResonance, pitchModulation = 0;
    float gain = phraseGain(playback, track, &project->instruments[track->note.instrument]);
    if (track->note.fx[fxDMD].isOn) engine = track->note.fx[fxDMD].fxValue;
    decay = slewEngineFX(track, fxDDC, track->note.fx[fxDDC].isOn ? track->note.fx[fxDDC].fxValue : decay);
    tone = slewEngineFX(track, fxDTO, track->note.fx[fxDTO].isOn ? track->note.fx[fxDTO].fxValue : tone);
    sweep = slewEngineFX(track, fxDSW, track->note.fx[fxDSW].isOn ? track->note.fx[fxDSW].fxValue : sweep);
    noise = slewEngineFX(track, fxDNO, track->note.fx[fxDNO].isOn ? track->note.fx[fxDNO].fxValue : noise);
    fm = slewEngineFX(track, fxDFM, track->note.fx[fxDFM].isOn ? track->note.fx[fxDFM].fxValue : fm);
    drive = slewEngineFX(track, fxDDR, track->note.fx[fxDDR].isOn ? track->note.fx[fxDDR].fxValue : drive);
    cutoff = instrumentFXCutoff(slewEngineFX(track, fxDCF, track->note.fx[fxDCF].isOn ? track->note.fx[fxDCF].fxValue : filterControlFromCutoff(cutoff)));
    resonance = slewEngineFX(track, fxDRS, track->note.fx[fxDRS].isOn ? track->note.fx[fxDRS].fxValue : resonance);
    for (int i = 0; i < 4; ++i) {
      PlaybackModState* mod = &track->note.modulation[i]; if (!mod->modulation) continue;
      int value = playbackModScaleToRange(mod->outValue, 255);
      switch (mod->modulation->destination) {
        case 1: gain = modulationIsAdditive(mod->modulation->type) ? gain + value / 255.0f : value * track->note.volume / (255.0f * PHRASE_VOLUME_MAX); break;
        case 2: pitchModulation += playbackModScaleToRange(mod->outValue, 1200); break;
        case 3: decay += value; break; case 4: tone += value; break; case 5: sweep += value; break;
        case 6: noise += value; break; case 7: fm += value; break; case 8: drive += value; break;
        case 9: cutoff = playbackModulateCutoff(cutoff, mod); break; case 10: resonance += value; break;
      }
    }
    InstrumentDrumSynth configured = *d;
    configured.engine = (DrumSynthEngine)clampInt(engine, 0, sophie ? 3 : 11);
    configured.decay = (uint8_t)clampInt(decay, 0, 255); configured.tone = (uint8_t)clampInt(tone, 0, 255);
    configured.sweep = (uint8_t)clampInt(sweep, 0, 255); configured.noise = (uint8_t)clampInt(noise, 0, 255);
    configured.fm = (uint8_t)clampInt(fm, 0, 255); configured.drive = (uint8_t)clampInt(drive, 0, 255);
    if (sophie) {
      auto& amp = static_cast<InstrumentVoicePostSettings&>(configured);
      int attack = track->note.fx[fxEAT].isOn ? track->note.fx[fxEAT].fxValue : amp.attack;
      int ampDecay = track->note.fx[fxEDC].isOn ? track->note.fx[fxEDC].fxValue : amp.decay;
      int sustain = track->note.fx[fxESU].isOn ? track->note.fx[fxESU].fxValue : amp.sustain;
      int release = track->note.fx[fxERL].isOn ? track->note.fx[fxERL].fxValue : amp.release;
      int shape = track->note.fx[fxESH].isOn ? track->note.fx[fxESH].fxValue : amp.envelopeShape;
      int unusedDecay = 0, unusedColor = 0;
      applyVoicePostModulations(track, InstrumentType::DigiSophie, &attack, &ampDecay, &sustain,
        &release, &shape, &unusedDecay, &unusedColor);
      amp.attack = attack; amp.decay = ampDecay; amp.sustain = sustain; amp.release = release; amp.envelopeShape = shape;
    }
    recordLiveControls(track, {configured.decay, configured.tone, configured.sweep, configured.noise, configured.fm, configured.drive},
                       filterControlFromCutoff((float)clampInt(cutoff, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ)),
                       clampInt(resonance, 0, 255));
    for (int slot = 0; slot < track->chordVoiceCount; ++slot) {
      uint8_t note = track->chordPitchFinal[slot];
      int cents = note == EMPTY_VALUE_8 ? 6000 :
        (project->linearPitch ? project->pitchTable.values[note] : (note + 12) * 100) + track->note.fineOffset + pitchModulation;
      voices[slot]->configure(&configured, (float)cents, (gain < 0.0f ? 0.0f : gain) / track->chordVoiceCount,
        (uint16_t)clampInt(cutoff, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ), (uint8_t)clampInt(resonance, 0, 255), sophie);
    }
  }
}

static void updateMMEVoices(ChipNomadState* state) {
  if (!state->mmeVoices[0][0]) return;
  Project* project = &state->audioProject;
  PlaybackState* playback = &state->playbackState;
  for (int trackIdx = 0; trackIdx < voiceOwnerLimit(state); ++trackIdx) {
    if (!voiceOwnerValid(state, trackIdx)) continue;
    PlaybackTrackState* track = voiceOwnerState(state, trackIdx);
    MMEVoice** voices = state->mmeVoices[trackIdx];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 ||
        project->instruments[track->note.instrument].type != InstrumentType::MME) { for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) voices[slot]->kill(); continue; }
    InstrumentMME* m = &project->instruments[track->note.instrument].chip.mme;
    int model = (int)m->model, waves = m->waves, interval = m->interval, amount = m->amount;
    int flow = m->flow, feedback = m->feedback, shaper = m->shaper;
    int cutoff = m->filterCutoffHz, resonance = m->filterResonance, pitch = 0;
    float gain = phraseGain(playback, track, &project->instruments[track->note.instrument]);
    if (track->note.fx[fxMMD].isOn) model = track->note.fx[fxMMD].fxValue;
    waves = slewEngineFX(track, fxMWV, track->note.fx[fxMWV].isOn ? track->note.fx[fxMWV].fxValue : waves);
    interval = slewEngineFX(track, fxMIN, track->note.fx[fxMIN].isOn ? track->note.fx[fxMIN].fxValue : interval);
    amount = slewEngineFX(track, fxMAM, track->note.fx[fxMAM].isOn ? track->note.fx[fxMAM].fxValue : amount);
    flow = slewEngineFX(track, fxMFL, track->note.fx[fxMFL].isOn ? track->note.fx[fxMFL].fxValue : flow);
    feedback = slewEngineFX(track, fxMFB, track->note.fx[fxMFB].isOn ? track->note.fx[fxMFB].fxValue : feedback);
    shaper = slewEngineFX(track, fxMSH, track->note.fx[fxMSH].isOn ? track->note.fx[fxMSH].fxValue : shaper);
    cutoff = instrumentFXCutoff(slewEngineFX(track, fxMCF, track->note.fx[fxMCF].isOn ? track->note.fx[fxMCF].fxValue : filterControlFromCutoff(cutoff)));
    resonance = slewEngineFX(track, fxMRS, track->note.fx[fxMRS].isOn ? track->note.fx[fxMRS].fxValue : resonance);
    for (int i = 0; i < 4; ++i) {
      PlaybackModState* mod = &track->note.modulation[i]; if (!mod->modulation) continue;
      int value = playbackModScaleToRange(mod->outValue, 255);
      switch (mod->modulation->destination) {
        case 1: gain = modulationIsAdditive(mod->modulation->type) ? gain + value / 255.0f : value / 255.0f; break;
        case 2: pitch += playbackModScaleToRange(mod->outValue, 1200); break;
        case 3: waves += value; break; case 4: interval += value; break; case 5: amount += value; break;
        case 6: flow += value; break; case 7: feedback += value; break; case 8: shaper += value; break;
        case 9: cutoff = playbackModulateCutoff(cutoff, mod); break; case 10: resonance += value; break;
      }
    }
    InstrumentMME configured = *m;
    configured.model = (MMEModel)clampInt(model, 0, (int)MMEModel::totalCount - 1);
    configured.waves = (uint8_t)clampInt(waves, 0, 255); configured.interval = (uint8_t)clampInt(interval, 0, 255);
    configured.amount = (uint8_t)clampInt(amount, 0, 255); configured.flow = (uint8_t)clampInt(flow, 0, 255);
    configured.feedback = (uint8_t)clampInt(feedback, 0, 255); configured.shaper = (uint8_t)clampInt(shaper, 0, 255);
    recordLiveControls(track, {configured.waves, configured.interval, configured.amount, configured.flow, configured.feedback, configured.shaper},
                       filterControlFromCutoff((float)clampInt(cutoff, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ)),
                       clampInt(resonance, 0, 255));
    int attack = configured.attack, decay = configured.decay, sustain = configured.sustain, release = configured.release;
    int shape = configured.envelopeShape, triggerDecay = 0, triggerColor = 0;
    if (track->note.fx[fxEAT].isOn) attack = track->note.fx[fxEAT].fxValue;
    if (track->note.fx[fxEDC].isOn) decay = track->note.fx[fxEDC].fxValue;
    if (track->note.fx[fxESU].isOn) sustain = track->note.fx[fxESU].fxValue;
    if (track->note.fx[fxERL].isOn) release = track->note.fx[fxERL].fxValue;
    if (track->note.fx[fxESH].isOn) shape = track->note.fx[fxESH].fxValue;
    applyVoicePostModulations(track, InstrumentType::MME, &attack, &decay, &sustain, &release,
                              &shape, &triggerDecay, &triggerColor);
    configured.attack = (uint8_t)attack; configured.decay = (uint8_t)decay; configured.sustain = (uint8_t)sustain;
    configured.release = (uint8_t)release; configured.envelopeShape = (uint8_t)shape;
    for (int slot = 0; slot < track->chordVoiceCount; ++slot) {
      uint8_t note = track->chordPitchFinal[slot];
      int cents = note == EMPTY_VALUE_8 ? 6000 :
        (project->linearPitch ? project->pitchTable.values[note] : (note + 12) * 100) + track->note.fineOffset + pitch;
      voices[slot]->configure(&configured, (float)cents, (gain < 0.0f ? 0.0f : gain) / track->chordVoiceCount,
        (uint16_t)clampInt(cutoff, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ), (uint8_t)clampInt(resonance, 0, 255));
    }
  }
}

static void updateMonkVoices(ChipNomadState* state) {
  if (!state->monkVoices[0][0]) return;
  Project* project = &state->audioProject;
  PlaybackState* playback = &state->playbackState;
  for (int trackIdx = 0; trackIdx < voiceOwnerLimit(state); ++trackIdx) {
    if (!voiceOwnerValid(state, trackIdx)) continue;
    PlaybackTrackState* track = voiceOwnerState(state, trackIdx);
    MonkSynthVoice** voices = state->monkVoices[trackIdx];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 ||
        project->instruments[track->note.instrument].type != InstrumentType::Monk) { for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) voices[slot]->kill(); continue; }
    InstrumentMonk* m = &project->instruments[track->note.instrument].chip.monk;
    int vowel = m->vowel, character = m->character, breath = m->breath;
    int glide = m->glide, vibrato = m->vibrato, rate = m->rate;
    int pitch = 0;
    float gain = phraseGain(playback, track, &project->instruments[track->note.instrument]);
    vowel = slewEngineFX(track, fxMWV, track->note.fx[fxMWV].isOn ? track->note.fx[fxMWV].fxValue : vowel);
    character = slewEngineFX(track, fxMIN, track->note.fx[fxMIN].isOn ? track->note.fx[fxMIN].fxValue : character);
    breath = slewEngineFX(track, fxMAM, track->note.fx[fxMAM].isOn ? track->note.fx[fxMAM].fxValue : breath);
    glide = slewEngineFX(track, fxMFL, track->note.fx[fxMFL].isOn ? track->note.fx[fxMFL].fxValue : glide);
    vibrato = slewEngineFX(track, fxMFB, track->note.fx[fxMFB].isOn ? track->note.fx[fxMFB].fxValue : vibrato);
    rate = slewEngineFX(track, fxMSH, track->note.fx[fxMSH].isOn ? track->note.fx[fxMSH].fxValue : rate);
    for (int i = 0; i < 4; ++i) {
      PlaybackModState* mod = &track->note.modulation[i]; if (!mod->modulation) continue;
      int value = playbackModScaleToRange(mod->outValue, 255);
      switch (mod->modulation->destination) {
        case 1: gain = modulationIsAdditive(mod->modulation->type) ? gain + value / 255.0f : value / 255.0f; break;
        case 2: pitch += playbackModScaleToRange(mod->outValue, 1200); break;
        case 3: vowel += value; break; case 4: character += value; break; case 5: breath += value; break;
        case 6: glide += value; break; case 7: vibrato += value; break; case 8: rate += value; break;
      }
    }
    InstrumentMonk configured = *m;
    for (int parameter = monkUnison; parameter < monkParameterCount; ++parameter) {
      const auto& control = monkControls[parameter];
      int value = track->note.fx[control.fx].isOn ? track->note.fx[control.fx].fxValue : monkValue(*m, parameter);
      // Voice count is discrete; the native engine smooths its gain transition.
      if (parameter != monkUnison) value = slewEngineFX(track, (FX)control.fx, value);
      *monkParameter(&configured, parameter) = std::clamp(value, control.minimum, control.maximum);
    }
    configured.vowel = (uint8_t)clampInt(vowel, 0, 255); configured.character = (uint8_t)clampInt(character, 0, 255);
    configured.breath = (uint8_t)clampInt(breath, 0, 255); configured.glide = (uint8_t)clampInt(glide, 0, 255);
    configured.vibrato = (uint8_t)clampInt(vibrato, 0, 255); configured.rate = (uint8_t)clampInt(rate, 0, 255);
    recordLiveControls(track, {configured.character, configured.breath, configured.glide, configured.vibrato, configured.rate,
                               (configured.unison - monkControls[monkUnison].minimum) * 255 /
                                 (monkControls[monkUnison].maximum - monkControls[monkUnison].minimum),
                               configured.detune, configured.voiceSpread});
    int attack = configured.attack, decay = configured.decay, sustain = configured.sustain, release = configured.release;
    if (track->note.fx[fxEAT].isOn) attack = track->note.fx[fxEAT].fxValue;
    if (track->note.fx[fxEDC].isOn) decay = track->note.fx[fxEDC].fxValue;
    if (track->note.fx[fxESU].isOn) sustain = track->note.fx[fxESU].fxValue;
    if (track->note.fx[fxERL].isOn) release = track->note.fx[fxERL].fxValue;
    configured.attack = (uint8_t)attack; configured.decay = (uint8_t)decay; configured.sustain = (uint8_t)sustain;
    configured.release = (uint8_t)release;
    for (int slot = 0; slot < track->chordVoiceCount; ++slot) {
      uint8_t note = track->chordPitchFinal[slot];
      int cents = note == EMPTY_VALUE_8 ? 6000 :
        (project->linearPitch ? project->pitchTable.values[note] : (note + 12) * 100) + track->note.fineOffset + pitch;
      voices[slot]->configure(&configured, (float)cents, (gain < 0.0f ? 0.0f : gain) / track->chordVoiceCount);
    }
  }
}

// Bass808 voice update.  Mirrors updateDrumSynthVoices: reads the
// InstrumentBass808 struct + per-row FX + modulation, runs the values
// through slewEngineFX for smoothing, and calls Bass808Voice::configure
// on every chord slot.  The glide byte is passed straight through so the
// voice can update its one-pole coefficient without resetting the target.
static void updateBass808Voices(ChipNomadState* state) {
  if (!state->bass808Voices[0][0]) return;
  Project* project = &state->audioProject;
  PlaybackState* playback = &state->playbackState;
  for (int trackIdx = 0; trackIdx < voiceOwnerLimit(state); ++trackIdx) {
    if (!voiceOwnerValid(state, trackIdx)) continue;
    PlaybackTrackState* track = voiceOwnerState(state, trackIdx);
    Bass808Voice** voices = state->bass808Voices[trackIdx];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 ||
        project->instruments[track->note.instrument].type != InstrumentType::Bass808) {
      for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) voices[slot]->kill();
      continue;
    }
    InstrumentBass808* b = &project->instruments[track->note.instrument].chip.bass808;
    int waveform = b->waveform, subWaveform = b->subWaveform, subLevel = b->subLevel;
    int drive = b->drive, glide = b->glide;
    int cutoff = b->filterCutoffHz, resonance = b->filterResonance, pitchModulation = 0;
    float gain = phraseGain(playback, track, &project->instruments[track->note.instrument]);
    // Per-row FX overrides, applied through the shared slew so changes
    // don't click.  Each fxBxx is set up in the Bass808 factory entry
    // and resolves to its own fxIndex slot in PlaybackNoteState::fx[].
    if (track->note.fx[fxBWF].isOn) waveform = track->note.fx[fxBWF].fxValue;
    if (track->note.fx[fxBSW].isOn) subWaveform = track->note.fx[fxBSW].fxValue;
    subLevel = slewEngineFX(track, fxBSL, track->note.fx[fxBSL].isOn ? track->note.fx[fxBSL].fxValue : subLevel);
    drive = slewEngineFX(track, fxBDR, track->note.fx[fxBDR].isOn ? track->note.fx[fxBDR].fxValue : drive);
    glide = slewEngineFX(track, fxGLD, track->note.fx[fxGLD].isOn ? track->note.fx[fxGLD].fxValue : glide);
    cutoff = instrumentFXCutoff(slewEngineFX(track, fxB80CF, track->note.fx[fxB80CF].isOn ? track->note.fx[fxB80CF].fxValue : filterControlFromCutoff(cutoff)));
    resonance = slewEngineFX(track, fxB80RS, track->note.fx[fxB80RS].isOn ? track->note.fx[fxB80RS].fxValue : resonance);
    // Modulation destinations: 1=Volume, 2=Pitch, 3=Wave, 4=SubWave,
    // 5=SubLvl, 6=Drive, 7=Glide, 8=Cutoff, 9=Reso.
    for (int i = 0; i < 4; ++i) {
      PlaybackModState* mod = &track->note.modulation[i]; if (!mod->modulation) continue;
      int value = playbackModScaleToRange(mod->outValue, 255);
      switch (mod->modulation->destination) {
        case 1: gain = modulationIsAdditive(mod->modulation->type) ? gain + value / 255.0f : value * track->note.volume / (255.0f * PHRASE_VOLUME_MAX); break;
        case 2: pitchModulation += playbackModScaleToRange(mod->outValue, 1200); break;
        case 3: waveform += value; break;
        case 4: subWaveform += value; break;
        case 5: subLevel += value; break;
        case 6: drive += value; break;
        case 7: glide += value; break;
        case 8: cutoff = playbackModulateCutoff(cutoff, mod); break;
        case 9: resonance += value; break;
      }
    }
    InstrumentBass808 configured = *b;
    if (track->note.fx[fxEAT].isOn) configured.attack = track->note.fx[fxEAT].fxValue;
    if (track->note.fx[fxEDC].isOn) configured.decay = track->note.fx[fxEDC].fxValue;
    if (track->note.fx[fxESU].isOn) configured.sustain = track->note.fx[fxESU].fxValue;
    if (track->note.fx[fxERL].isOn) configured.release = track->note.fx[fxERL].fxValue;
    configured.waveform = (uint8_t)clampInt(waveform, 0, (int)Bass808Waveform::totalCount - 1);
    configured.subWaveform = (uint8_t)clampInt(subWaveform, 0, 4);
    configured.subLevel = (uint8_t)clampInt(subLevel, 0, 255);
    configured.drive = (uint8_t)clampInt(drive, 0, 255);
    configured.glide = (uint8_t)clampInt(glide, 0, 255);
    recordLiveControls(track, {configured.waveform, configured.subWaveform, configured.subLevel, configured.drive, configured.glide, 0},
                       filterControlFromCutoff((float)clampInt(cutoff, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ)),
                       clampInt(resonance, 0, 255));
    for (int slot = 0; slot < track->chordVoiceCount; ++slot) {
      uint8_t note = track->chordPitchFinal[slot];
      int cents = note == EMPTY_VALUE_8 ? 6000 :
        (project->linearPitch ? project->pitchTable.values[note] : (note + 12) * 100) + track->note.fineOffset + pitchModulation;
      voices[slot]->configure(&configured, (float)cents,
        (gain < 0.0f ? 0.0f : gain) / track->chordVoiceCount,
        (uint16_t)clampInt(cutoff, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ),
        (uint8_t)clampInt(resonance, 0, 255),
        (uint8_t)clampInt(glide, 0, 255));
    }
  }
}

static void updateSinteredVoices(ChipNomadState* state) {
  if (!state->sinteredVoices[0][0]) return;
  Project* project = &state->audioProject;
  PlaybackState* playback = &state->playbackState;
  for (int trackIdx = 0; trackIdx < voiceOwnerLimit(state); ++trackIdx) {
    if (!voiceOwnerValid(state, trackIdx)) continue;
    PlaybackTrackState* track = voiceOwnerState(state, trackIdx);
    SinteredVoice** voices = state->sinteredVoices[trackIdx];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 ||
        project->instruments[track->note.instrument].type != InstrumentType::Sintered) { for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) voices[slot]->kill(); continue; }
    InstrumentSintered* s = &project->instruments[track->note.instrument].chip.sintered;
    int model = (int)s->model, decay = s->decay, mod = s->mod, a = s->a, b = s->b, motion = s->motion, c = s->c;
    int cutoff = s->filterCutoffHz, resonance = s->filterResonance, pitch = 0;
    float gain = phraseGain(playback, track, &project->instruments[track->note.instrument]);
    if (track->note.fx[fxSMDL].isOn) model = track->note.fx[fxSMDL].fxValue;
    decay = slewEngineFX(track, fxSDC, track->note.fx[fxSDC].isOn ? track->note.fx[fxSDC].fxValue : decay);
    mod = slewEngineFX(track, fxSMD, track->note.fx[fxSMD].isOn ? track->note.fx[fxSMD].fxValue : mod);
    a = slewEngineFX(track, fxSA, track->note.fx[fxSA].isOn ? track->note.fx[fxSA].fxValue : a);
    b = slewEngineFX(track, fxSB, track->note.fx[fxSB].isOn ? track->note.fx[fxSB].fxValue : b);
    motion = slewEngineFX(track, fxSMO, track->note.fx[fxSMO].isOn ? track->note.fx[fxSMO].fxValue : motion);
    c = slewEngineFX(track, fxSC, track->note.fx[fxSC].isOn ? track->note.fx[fxSC].fxValue : c);
    cutoff = instrumentFXCutoff(slewEngineFX(track, fxSCF3, track->note.fx[fxSCF3].isOn ? track->note.fx[fxSCF3].fxValue : filterControlFromCutoff(cutoff)));
    resonance = slewEngineFX(track, fxSRS3, track->note.fx[fxSRS3].isOn ? track->note.fx[fxSRS3].fxValue : resonance);
    for (int i = 0; i < 4; ++i) {
      PlaybackModState* stateMod = &track->note.modulation[i]; if (!stateMod->modulation) continue;
      int value = playbackModScaleToRange(stateMod->outValue, 255);
      switch (stateMod->modulation->destination) {
        case 1: gain = modulationIsAdditive(stateMod->modulation->type) ? gain + value / 255.0f : value / 255.0f; break;
        case 2: pitch += playbackModScaleToRange(stateMod->outValue, 1200); break;
        case 3: decay += value; break; case 4: mod += value; break; case 5: a += value; break;
        case 6: b += value; break; case 7: motion += value; break; case 8: c += value; break;
        case 9: cutoff = playbackModulateCutoff(cutoff, stateMod); break; case 10: resonance += value; break;
      }
    }
    InstrumentSintered configured = *s;
    configured.model = (SinteredModel)clampInt(model, 0, (int)SinteredModel::totalCount - 1);
    configured.decay = (uint8_t)clampInt(decay, 0, 255); configured.mod = (uint8_t)clampInt(mod, 0, 255);
    configured.a = (uint8_t)clampInt(a, 0, 255); configured.b = (uint8_t)clampInt(b, 0, 255);
    configured.motion = (uint8_t)clampInt(motion, 0, 255); configured.c = (uint8_t)clampInt(c, 0, 255);
    recordLiveControls(track, {configured.decay, configured.mod, configured.a, configured.b, configured.motion, configured.c},
                       filterControlFromCutoff((float)clampInt(cutoff, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ)),
                       clampInt(resonance, 0, 255));
    for (int slot = 0; slot < track->chordVoiceCount; ++slot) {
      uint8_t note = track->chordPitchFinal[slot];
      int cents = note == EMPTY_VALUE_8 ? 6000 :
        (project->linearPitch ? project->pitchTable.values[note] : (note + 12) * 100) + track->note.fineOffset + pitch;
      voices[slot]->configure(&configured, (float)cents, (gain < 0.0f ? 0.0f : gain) / track->chordVoiceCount,
        (uint16_t)clampInt(cutoff, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ), (uint8_t)clampInt(resonance, 0, 255));
    }
  }
}

static void updateBraidsVoices(ChipNomadState* state) {
  if (!state->braidsVoices[0][0]) return;
  Project* project = &state->audioProject;
  PlaybackState* playback = &state->playbackState;

  for (int trackIdx = 0; trackIdx < voiceOwnerLimit(state); trackIdx++) {
    if (!voiceOwnerValid(state, trackIdx)) continue;
    PlaybackTrackState* track = voiceOwnerState(state, trackIdx);
    BraidsVoice** voices = state->braidsVoices[trackIdx];
    if (!voices[0]) continue;

    if (track->note.instrument == EMPTY_VALUE_8 ||
        project->instruments[track->note.instrument].type != InstrumentType::Braids) {
      for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) voices[slot]->kill();
      continue;
    }

    InstrumentBraids* instrument = &project->instruments[track->note.instrument].chip.braids;
    int timbre = instrument->timbre;
    int color = instrument->color;
    int cutoff = instrument->filterCutoffHz;
    int resonance = instrument->filterResonance;
    int model = instrument->model;
    int pitchModulation = 0;
    int attack = instrument->attack, decay = instrument->decay, sustain = instrument->sustain;
    int release = instrument->release, shape = instrument->envelopeShape;
    int triggerDecay = decay, triggerColor = sustain;
    float gain = phraseGain(playback, track, &project->instruments[track->note.instrument]);

    if (track->note.fx[fxBMD].isOn) {
      model = clampInt(track->note.fx[fxBMD].fxValue, 0,
        braids::MACRO_OSC_SHAPE_LAST_ACCESSIBLE_FROM_META);
    }
    timbre = slewEngineFX(track, fxBTM, track->note.fx[fxBTM].isOn ? track->note.fx[fxBTM].fxValue : timbre / 129) * 129;
    color = slewEngineFX(track, fxBCL, track->note.fx[fxBCL].isOn ? track->note.fx[fxBCL].fxValue : color / 129) * 129;
    cutoff = instrumentFXCutoff(slewEngineFX(track, fxBCF, track->note.fx[fxBCF].isOn ? track->note.fx[fxBCF].fxValue : filterControlFromCutoff(cutoff)));
    resonance = slewEngineFX(track, fxBRS, track->note.fx[fxBRS].isOn ? track->note.fx[fxBRS].fxValue : resonance);

    for (int i = 0; i < 4; i++) {
      PlaybackModState* mod = &track->note.modulation[i];
      if (!mod->modulation) continue;
      switch (mod->modulation->destination) {
        case 1: {
          int value = playbackModScaleToRange(mod->outValue, 255);
          gain = modulationIsAdditive(mod->modulation->type)
            ? gain + value / 255.0f : value * track->note.volume / (255.0f * PHRASE_VOLUME_MAX);
          break;
        }
        case 2: pitchModulation += playbackModScaleToRange(mod->outValue, 1200); break;
        case 3: timbre += playbackModScaleToRange(mod->outValue, 32767); break;
        case 4: color += playbackModScaleToRange(mod->outValue, 32767); break;
        case 5: cutoff = playbackModulateCutoff(cutoff, mod); break;
        case 6: resonance += playbackModScaleToRange(mod->outValue, 255); break;
      }
    }

    timbre = clampInt(timbre, 0, 32767);
    color = clampInt(color, 0, 32767);
    cutoff = clampInt(cutoff, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ);
    resonance = clampInt(resonance, 0, 255);
    recordLiveControls(track, {controlFromRange(timbre, 32767), controlFromRange(color, 32767)},
                       filterControlFromCutoff((float)cutoff), resonance);
    if (track->note.fx[fxEAT].isOn) attack = track->note.fx[fxEAT].fxValue;
    if (track->note.fx[fxEDC].isOn) decay = track->note.fx[fxEDC].fxValue;
    if (track->note.fx[fxESU].isOn) sustain = track->note.fx[fxESU].fxValue;
    if (track->note.fx[fxERL].isOn) release = track->note.fx[fxERL].fxValue;
    if (track->note.fx[fxESH].isOn) shape = track->note.fx[fxESH].fxValue;
    applyVoicePostModulations(track, InstrumentType::Braids, &attack, &decay, &sustain, &release,
                              &shape, &triggerDecay, &triggerColor);

    for (int slot = 0; slot < track->chordVoiceCount; ++slot) {
      BraidsVoice* voice = voices[slot];
      voice->setModel(model);
      voice->setParameters(timbre, color);
      voice->setGain(gain / track->chordVoiceCount);
      voice->setFilter(
        instrument->filterEnabled != 0,
        instrument->filterCharacter,
        static_cast<BraidsFilterMode>(instrument->filterMode > 2 ? 0 : instrument->filterMode),
        instrument->filterSlope24dB != 0,
        cutoff,
        resonance / 255.0f, instrument->filterColor);
      voice->setEnvelope(true,
        envelopeTime(attack), envelopeTime(decay), sustain / 255.0f, envelopeTime(release), shape);
      uint8_t note = track->chordPitchFinal[slot];
      if (note != EMPTY_VALUE_8) {
        int cents = (project->linearPitch ? project->pitchTable.values[note] : (note + 12) * 100)
          + track->note.fineOffset + pitchModulation;
        voice->setPitch(static_cast<int16_t>((cents * 128) / 100));
      }
    }

  }
}

// Records what a Plaits track plays, as the 00-FF values its page shows.
static void recordPlaitsControls(PlaybackTrackState* track, int harmonics, int timbre, int morph,
                                 int auxMix, int cutoff, int resonance) {
  recordLiveControls(track, {controlFromRange(harmonics, 32767), controlFromRange(timbre, 32767),
                             controlFromRange(morph, 32767), auxMix},
                     filterControlFromCutoff((float)cutoff), resonance);
}

static void updatePlaitsVoices(ChipNomadState* state) {
  if (!state->plaitsVoices[0][0]) return;
  Project* project = &state->audioProject;
  PlaybackState* playback = &state->playbackState;
  for (int trackIdx = 0; trackIdx < voiceOwnerLimit(state); ++trackIdx) {
    if (!voiceOwnerValid(state, trackIdx)) continue;
    PlaybackTrackState* track = voiceOwnerState(state, trackIdx);
    PlaitsVoice** voices = state->plaitsVoices[trackIdx];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 ||
        project->instruments[track->note.instrument].type != InstrumentType::Plaits) {
      for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) voices[slot]->kill();
      continue;
    }

    InstrumentPlaits* p = &project->instruments[track->note.instrument].chip.plaits;
    int engine = p->engine;
    int harmonics = p->harmonics;
    int timbre = p->timbre;
    int morph = p->morph;
    int auxMix = p->auxMix;
    int cutoff = p->filterCutoffHz;
    int resonance = p->filterResonance;
    int pitchModulation = 0;
    int attack = p->attack, decay = p->decay, sustain = p->sustain;
    int release = p->release, shape = p->envelopeShape;
    int triggerDecay = decay, triggerColor = sustain;
    float gain = phraseGain(playback, track, &project->instruments[track->note.instrument]);

    if (track->note.fx[fxPMD].isOn) engine = track->note.fx[fxPMD].fxValue;
    harmonics = slewEngineFX(track, fxPHA, track->note.fx[fxPHA].isOn ? track->note.fx[fxPHA].fxValue : harmonics / 129) * 129;
    timbre = slewEngineFX(track, fxPTM, track->note.fx[fxPTM].isOn ? track->note.fx[fxPTM].fxValue : timbre / 129) * 129;
    morph = slewEngineFX(track, fxPMO, track->note.fx[fxPMO].isOn ? track->note.fx[fxPMO].fxValue : morph / 129) * 129;
    auxMix = slewEngineFX(track, fxPAX, track->note.fx[fxPAX].isOn ? track->note.fx[fxPAX].fxValue : auxMix);
    cutoff = instrumentFXCutoff(slewEngineFX(track, fxPCF, track->note.fx[fxPCF].isOn ? track->note.fx[fxPCF].fxValue : filterControlFromCutoff(cutoff)));
    resonance = slewEngineFX(track, fxPRS, track->note.fx[fxPRS].isOn ? track->note.fx[fxPRS].fxValue : resonance);

    for (int i = 0; i < 4; ++i) {
      PlaybackModState* mod = &track->note.modulation[i];
      if (!mod->modulation) continue;
      int value = playbackModScaleToRange(mod->outValue, 255);
      switch (mod->modulation->destination) {
        case 1: gain = modulationIsAdditive(mod->modulation->type) ? gain + value / 255.0f : value * track->note.volume / (255.0f * PHRASE_VOLUME_MAX); break;
        case 2: pitchModulation += playbackModScaleToRange(mod->outValue, 1200); break;
        case 3: harmonics += playbackModScaleToRange(mod->outValue, 32767); break;
        case 4: timbre += playbackModScaleToRange(mod->outValue, 32767); break;
        case 5: morph += playbackModScaleToRange(mod->outValue, 32767); break;
        case 6: auxMix += value; break;
        case 7: cutoff = playbackModulateCutoff(cutoff, mod); break;
        case 8: resonance += value; break;
      }
    }

    engine = clampInt(engine, 0, 23);
    harmonics = clampInt(harmonics, 0, 32767);
    timbre = clampInt(timbre, 0, 32767);
    morph = clampInt(morph, 0, 32767);
    auxMix = clampInt(auxMix, 0, 255);
    cutoff = clampInt(cutoff, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ);
    resonance = clampInt(resonance, 0, 255);
    recordPlaitsControls(track, harmonics, timbre, morph, auxMix, cutoff, resonance);
    if (track->note.fx[fxEAT].isOn) attack = track->note.fx[fxEAT].fxValue;
    if (track->note.fx[fxEDC].isOn) decay = track->note.fx[fxEDC].fxValue;
    if (track->note.fx[fxESU].isOn) sustain = track->note.fx[fxESU].fxValue;
    if (track->note.fx[fxERL].isOn) release = track->note.fx[fxERL].fxValue;
    if (track->note.fx[fxESH].isOn) shape = track->note.fx[fxESH].fxValue;
    if (p->envelopeMode == 0) {
      if (track->note.fx[fxTDC].isOn) triggerDecay = track->note.fx[fxTDC].fxValue;
      if (track->note.fx[fxTCL].isOn) triggerColor = track->note.fx[fxTCL].fxValue;
    }
    applyVoicePostModulations(track, InstrumentType::Plaits, &attack, &decay, &sustain, &release,
                              &shape, &triggerDecay, &triggerColor);
    for (int slot = 0; slot < track->chordVoiceCount; ++slot) {
      uint8_t note = track->chordPitchFinal[slot];
      int cents = note == EMPTY_VALUE_8 ? 6000 :
        (project->linearPitch ? project->pitchTable.values[note] : (note + 12) * 100) +
        track->note.fineOffset + pitchModulation;
      PlaitsVoice* voice = voices[slot];
      voice->configure((uint8_t)engine, (uint16_t)harmonics, (uint16_t)timbre,
                       (uint16_t)morph, (uint8_t)auxMix, p->envelopeMode,
                       triggerDecay, triggerColor, cents / 100.0f, gain / track->chordVoiceCount);
      voice->setFilter(p->filterEnabled != 0, p->filterCharacter, p->filterMode, p->filterSlope24dB != 0,
                       cutoff, resonance / 255.0f, p->filterColor);
      voice->setEnvelope(envelopeTime(attack), envelopeTime(decay),
                         sustain / 255.0f, envelopeTime(release), shape);
    }
  }
}

static void updatePlaitsAltVoices(ChipNomadState* state) {
  if (!state->plaitsAltVoices[0][0]) return;
  Project* project = &state->audioProject;
  PlaybackState* playback = &state->playbackState;
  for (int trackIdx = 0; trackIdx < voiceOwnerLimit(state); ++trackIdx) {
    if (!voiceOwnerValid(state, trackIdx)) continue;
    PlaybackTrackState* track = voiceOwnerState(state, trackIdx);
    PlaitsAltVoice** voices = state->plaitsAltVoices[trackIdx];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 ||
        project->instruments[track->note.instrument].type != InstrumentType::PlaitsAlt) {
      for (int slot = 0; slot < CHORD_MAX_VOICES; ++slot) voices[slot]->kill();
      continue;
    }

    InstrumentPlaits* p = &project->instruments[track->note.instrument].chip.plaits;
    int engine = p->engine, harmonics = p->harmonics, timbre = p->timbre;
    int morph = p->morph, auxMix = p->auxMix, cutoff = p->filterCutoffHz;
    int resonance = p->filterResonance, pitchModulation = 0;
    int attack = p->attack, decay = p->decay, sustain = p->sustain;
    int release = p->release, shape = p->envelopeShape;
    int triggerDecay = decay, triggerColor = sustain;
    float gain = phraseGain(playback, track, &project->instruments[track->note.instrument]);
    if (track->note.fx[fxPMD].isOn) engine = track->note.fx[fxPMD].fxValue;
    harmonics = slewEngineFX(track, fxPHA, track->note.fx[fxPHA].isOn ? track->note.fx[fxPHA].fxValue : harmonics / 129) * 129;
    timbre = slewEngineFX(track, fxPTM, track->note.fx[fxPTM].isOn ? track->note.fx[fxPTM].fxValue : timbre / 129) * 129;
    morph = slewEngineFX(track, fxPMO, track->note.fx[fxPMO].isOn ? track->note.fx[fxPMO].fxValue : morph / 129) * 129;
    auxMix = slewEngineFX(track, fxPAX, track->note.fx[fxPAX].isOn ? track->note.fx[fxPAX].fxValue : auxMix);
    cutoff = instrumentFXCutoff(slewEngineFX(track, fxPCF, track->note.fx[fxPCF].isOn ? track->note.fx[fxPCF].fxValue : filterControlFromCutoff(cutoff)));
    resonance = slewEngineFX(track, fxPRS, track->note.fx[fxPRS].isOn ? track->note.fx[fxPRS].fxValue : resonance);
    for (int i = 0; i < 4; ++i) {
      PlaybackModState* mod = &track->note.modulation[i];
      if (!mod->modulation) continue;
      int value = playbackModScaleToRange(mod->outValue, 255);
      switch (mod->modulation->destination) {
        case 1: gain = modulationIsAdditive(mod->modulation->type) ? gain + value / 255.0f : value * track->note.volume / (255.0f * PHRASE_VOLUME_MAX); break;
        case 2: pitchModulation += playbackModScaleToRange(mod->outValue, 1200); break;
        case 3: harmonics += playbackModScaleToRange(mod->outValue, 32767); break;
        case 4: timbre += playbackModScaleToRange(mod->outValue, 32767); break;
        case 5: morph += playbackModScaleToRange(mod->outValue, 32767); break;
        case 6: auxMix += value; break;
        case 7: cutoff = playbackModulateCutoff(cutoff, mod); break;
        case 8: resonance += value; break;
      }
    }
    engine = clampInt(engine, 0, 23); harmonics = clampInt(harmonics, 0, 32767);
    timbre = clampInt(timbre, 0, 32767); morph = clampInt(morph, 0, 32767);
    auxMix = clampInt(auxMix, 0, 255); cutoff = clampInt(cutoff, FILTER_CUTOFF_MIN_HZ, FILTER_CUTOFF_MAX_HZ);
    resonance = clampInt(resonance, 0, 255);
    recordPlaitsControls(track, harmonics, timbre, morph, auxMix, cutoff, resonance);
    if (track->note.fx[fxEAT].isOn) attack = track->note.fx[fxEAT].fxValue;
    if (track->note.fx[fxEDC].isOn) decay = track->note.fx[fxEDC].fxValue;
    if (track->note.fx[fxESU].isOn) sustain = track->note.fx[fxESU].fxValue;
    if (track->note.fx[fxERL].isOn) release = track->note.fx[fxERL].fxValue;
    if (track->note.fx[fxESH].isOn) shape = track->note.fx[fxESH].fxValue;
    if (p->envelopeMode == 0) {
      if (track->note.fx[fxTDC].isOn) triggerDecay = track->note.fx[fxTDC].fxValue;
      if (track->note.fx[fxTCL].isOn) triggerColor = track->note.fx[fxTCL].fxValue;
    }
    applyVoicePostModulations(track, InstrumentType::PlaitsAlt, &attack, &decay, &sustain, &release,
                              &shape, &triggerDecay, &triggerColor);
    for (int slot = 0; slot < track->chordVoiceCount; ++slot) {
      uint8_t note = track->chordPitchFinal[slot];
      int cents = note == EMPTY_VALUE_8 ? 6000 :
        (project->linearPitch ? project->pitchTable.values[note] : (note + 12) * 100) +
        track->note.fineOffset + pitchModulation;
      PlaitsAltVoice* voice = voices[slot];
      voice->configure((uint8_t)engine, (uint16_t)harmonics, (uint16_t)timbre,
        (uint16_t)morph, (uint8_t)auxMix, p->envelopeMode, triggerDecay, triggerColor,
        cents / 100.0f, gain / track->chordVoiceCount);
      voice->setFilter(p->filterEnabled != 0, p->filterCharacter, p->filterMode, p->filterSlope24dB != 0,
        cutoff, resonance / 255.0f, p->filterColor);
      voice->setEnvelope(envelopeTime(attack), envelopeTime(decay),
        sustain / 255.0f, envelopeTime(release), shape);
    }
  }
}

static void detectAYPitchConflicts(ChipNomadState* state) {
  // Independent AY instances cannot fight over a shared tone generator.
  for (int i = 0; i < PROJECT_MAX_TRACKS; i++) state->trackWarnings[i] = 0;
}

void chipnomadSetQuality(ChipNomadState* state, ChipNomadQuality quality) {
  for (int i = 0; i < PROJECT_MAX_CHIPS; i++) {
    if (state->chips[i]) {
      state->chips[i]->setQuality(quality);
    }
  }
  for (auto* chip : state->layerAYChips) if (chip) chip->setQuality(quality);
}

void chipnomadSetBraidsSettings(ChipNomadState* state, uint8_t bits,
                               uint8_t drift, uint8_t signature,
                               uint32_t signatureSeed) {
  if (!state) return;
  state->braidsBits = bits;
  state->braidsDrift = drift;
  state->braidsSignature = signature;
  state->braidsSignatureSeed = signatureSeed;
  for (int i = 0; i < PROJECT_MAX_TRACKS; ++i) {
    for (int voice = 0; voice < CHORD_MAX_VOICES; ++voice)
      if (state->braidsVoices[i][voice]) state->braidsVoices[i][voice]->setGlobalSettings(bits, drift, signature,
        signatureSeed);
  }
}


static bool nativeControlActive(const PlaybackTrackState* track,const Instrument* instrument,int generic) {
  const auto* d=instrumentNativeModDestination(instrument->type,generic);
  if(!d)return false;
  if(track->note.fx[d->fx].isOn)return true;
  for(const auto& mod:track->note.modulation)if(mod.modulation&&instrumentGenericModDestination(instrument->type,mod.modulation->destination)==generic)return true;
  return false;
}

static int nativeControlValue(PlaybackTrackState* track,const Instrument* instrument,int generic) {
  const auto* d=instrumentNativeModDestination(instrument->type,generic);
  if(!d)return 0;
  int value=track->note.fx[d->fx].isOn?track->note.fx[d->fx].fxValue:instrumentNativeControlValue(instrument,generic);
  if(generic==genericModFMBrightness||(generic>=genericModFMOperator1&&generic<=genericModFMOperator6)||(generic>=genericModFMTime&&generic<=genericModFMLFODepth)||generic==genericModSIDPulse||generic==genericModSIDCutoff)value=slewEngineFX(track,FX(d->fx),value);
  for(const auto& mod:track->note.modulation) {
    if(!mod.modulation||instrumentGenericModDestination(instrument->type,mod.modulation->destination)!=generic)continue;
    int amount=playbackModScaleToRange(mod.outValue,d->range);
    value=modulationIsAdditive(mod.modulation->type)?value+amount:amount;
  }
  return clampInt(value,0,d->range);
}

static void configureOperatorLevels(InstrumentFMTone& tone,PlaybackTrackState* track,const Instrument* instrument) {
  auto advance=[&](uint16_t target,uint16_t& current,uint16_t& remaining) {
    if(!target)return;
    if(!track->slewTicks||!remaining)current=target;
    else { int distance=int(target)-current;int step=distance/int(remaining);
      if(!step&&distance)step=distance<0?-1:1;
      current+=step;--remaining;
    }
  };
  for(int op=0;op<6;++op)for(int p=0;p<12;++p)
    advance(track->note.nativeFM.operators[op][p],track->note.nativeFMCurrent.operators[op][p],track->note.nativeFMRemaining.operators[op][p]);
  for(int p=0;p<6;++p)advance(track->note.nativeFM.global[p],track->note.nativeFMCurrent.global[p],track->note.nativeFMRemaining.global[p]);
  tone.direct = track->note.nativeFMCurrent;
  for(int op=0;op<6;++op) {
    tone.operatorLevel[op]=0;
    auto fx=FX(fxOL1+op);NativeFXInfo info{};
    if(track->note.fx[fx].isOn&&instrumentNativeFXInfo(instrument,fx,&info))
      tone.operatorLevel[op]=clampInt(slewEngineFX(track,fx,track->note.fx[fx].fxValue),0,info.maximum)+1;
  }
  for(const auto& mod:track->note.modulation) {
    if(!mod.modulation)continue;
    int g=instrumentGenericModDestination(instrument->type,mod.modulation->destination),fx,op;
    if(!nativeFMModTarget(g,&fx,&op))continue;
    NativeFXInfo info{};if(!instrumentNativeFXInfo(instrument,fx,&info,op))continue;
    uint16_t* target=fx>=fxOL1&&fx<=fxOL6?nullptr:fx>=fxLFR?&tone.direct.global[fx-fxLFR]:&tone.direct.operators[op][fx-fxOAR];
    int base=target?(*target?*target-1:info.preset):(tone.operatorLevel[op]?tone.operatorLevel[op]-1:info.preset);
    int amount=playbackModScaleToRange(mod.outValue,info.maximum);
    int value=clampInt(modulationIsAdditive(mod.modulation->type)?base+amount:amount,info.minimum,info.maximum);
    if(target)*target=value+1;else tone.operatorLevel[op]=value+1;
  }
}

static void configureFMAmp(InstrumentFMAmp& amp, const PlaybackTrackState* track, InstrumentType type) {
  int attack=amp.attack,decay=amp.decay,sustain=amp.sustain,release=amp.release;
  int shape=amp.envelopeShape,triggerDecay=0,triggerColor=0;
  if(track->note.fx[fxEAT].isOn)attack=track->note.fx[fxEAT].fxValue;
  if(track->note.fx[fxEDC].isOn)decay=track->note.fx[fxEDC].fxValue;
  if(track->note.fx[fxESU].isOn)sustain=track->note.fx[fxESU].fxValue;
  if(track->note.fx[fxERL].isOn)release=track->note.fx[fxERL].fxValue;
  if(track->note.fx[fxESH].isOn)shape=track->note.fx[fxESH].fxValue;
  applyVoicePostModulations(track,type,&attack,&decay,&sustain,&release,&shape,&triggerDecay,&triggerColor);
  amp.attack=attack;amp.decay=decay;amp.sustain=sustain;amp.release=release;amp.envelopeShape=shape;
}

struct NativeFMGainPitch {
  float gain;
  int pitch;
};

static inline NativeFMGainPitch nativeFMGainPitch(const PlaybackState* playback,
                                                   const PlaybackTrackState* track,
                                                   const Instrument* instrument) {
  NativeFMGainPitch result{phraseGain(playback, track, instrument), 0};
  for (const auto& mod : track->note.modulation) {
    if (!mod.modulation) continue;
    if (mod.modulation->destination == 1) {
      float value = playbackModScaleToRange(mod.outValue, 255) / 255.0f;
      result.gain = modulationIsAdditive(mod.modulation->type) ? result.gain + value : value;
    } else if (mod.modulation->destination == 2) {
      result.pitch += playbackModScaleToRange(mod.outValue, 1200);
    }
  }
  return result;
}

static void updateOPLLVoices(ChipNomadState* state) {
  if (!state->opllVoices[0][0]) return;
  auto* project = &state->audioProject;
  auto* playback = &state->playbackState;
  for (int t = 0; t < voiceOwnerLimit(state); ++t) {
    if (!voiceOwnerValid(state, t)) continue;
    auto* track = voiceOwnerState(state, t); auto* voices = state->opllVoices[t];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 || !isOPLL(project->instruments[track->note.instrument].type)) {
      for (int v = 0; v < CHORD_MAX_VOICES; ++v) voices[v]->kill();
      continue;
    }
    auto* instrument = &project->instruments[track->note.instrument];
    const auto levels = nativeFMGainPitch(playback, track, instrument);
    float gain = levels.gain; int pitch = levels.pitch;
    auto configured=instrument->chip.opll;
    configureFMAmp(configured.amp,track,instrument->type);
    configureOperatorLevels(configured.tone,track,instrument);
    if(nativeControlActive(track,instrument,genericModFMFeedback))configured.tone.feedback=nativeControlValue(track,instrument,genericModFMFeedback)+1;
    for (int v = 0; v < track->chordVoiceCount; ++v) {
      uint8_t note = track->chordPitchFinal[v];
      int cents = note == EMPTY_VALUE_8 ? 6000 :
        (project->linearPitch ? project->pitchTable.values[note] : (note + 12) * 100) + track->note.fineOffset + pitch;
      voices[v]->configure(&configured, cents, gain / track->chordVoiceCount);
    }
  }
}

template<typename Voice>
static void prepareNativePreview(ChipNomadState* state, Voice* voice, uint8_t bit) {
  if (!(state->nativePreviewReady & bit)) {
    voice->init((float)state->sampleRate);
    state->nativePreviewReady |= bit;
  }
}

int chipnomadQueueOPLLPreview(ChipNomadState* state, int track, const InstrumentOPLL* patch) {
  if (!state || !state->audioCommands || track < 0 || track >= PROJECT_MAX_TRACKS) return 0;
  if (patch) prepareNativePreview(state, state->opllPreview, 32);
  return state->audioCommands->pushCommand(11, track, patch ? 1 : 0, 0, 0, nullptr, patch);
}
static void updateOPLVoices(ChipNomadState* state) {
  if (!state->oplVoices[0][0]) return;
  auto* project = &state->audioProject;
  auto* playback = &state->playbackState;
  for (int t = 0; t < voiceOwnerLimit(state); ++t) {
    if (!voiceOwnerValid(state, t)) continue;
    auto* track = voiceOwnerState(state, t); auto* voices = state->oplVoices[t];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 || !isOPL(project->instruments[track->note.instrument].type)) {
      for (int v = 0; v < CHORD_MAX_VOICES; ++v) voices[v]->kill();
      continue;
    }
    auto* instrument = &project->instruments[track->note.instrument];
    const auto levels = nativeFMGainPitch(playback, track, instrument);
    float gain = levels.gain; int pitch = levels.pitch;
    auto configured=instrument->chip.opl;
    configureFMAmp(configured.amp,track,instrument->type);
    configureOperatorLevels(configured.tone,track,instrument);
    if(nativeControlActive(track,instrument,genericModFMFeedback))configured.tone.feedback=nativeControlValue(track,instrument,genericModFMFeedback)+1;
    for (int v = 0; v < track->chordVoiceCount; ++v) {
      uint8_t note = track->chordPitchFinal[v];
      int cents = note == EMPTY_VALUE_8 ? 6000 :
        (project->linearPitch ? project->pitchTable.values[note] : (note + 12) * 100) + track->note.fineOffset + pitch;
      voices[v]->configure(instrument->type, &configured, cents, gain / track->chordVoiceCount);
    }
  }
}

int chipnomadQueueOPLPreview(ChipNomadState* state,int track,InstrumentType type,const InstrumentOPL* patch){
  if(!state||!state->audioCommands||track<0||track>=PROJECT_MAX_TRACKS||!isOPL(type))return 0;
  if (patch) prepareNativePreview(state, state->oplPreview, 8);
  return state->audioCommands->pushCommand(12,track,patch?1:0,int(type),0,nullptr,nullptr,patch);
}
static void updateFourOpVoices(ChipNomadState* state) {
  if (!state->fourOpVoices[0][0]) return;
  auto* project = &state->audioProject;
  auto* playback = &state->playbackState;
  for (int t = 0; t < voiceOwnerLimit(state); ++t) {
    if (!voiceOwnerValid(state, t)) continue;
    auto* track = voiceOwnerState(state, t); auto* voices = state->fourOpVoices[t];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 || !isFourOp(project->instruments[track->note.instrument].type)) {
      for (int v = 0; v < CHORD_MAX_VOICES; ++v) voices[v]->kill();
      continue;
    }
    auto* instrument = &project->instruments[track->note.instrument];
    const auto levels = nativeFMGainPitch(playback, track, instrument);
    float gain = levels.gain; int pitch = levels.pitch;
    auto configured=instrument->chip.fourOp;
    configureFMAmp(configured.amp,track,instrument->type);
    configureOperatorLevels(configured.tone,track,instrument);
    if(nativeControlActive(track,instrument,genericModFMFeedback))configured.tone.feedback=nativeControlValue(track,instrument,genericModFMFeedback)+1;
    for (int v = 0; v < track->chordVoiceCount; ++v) {
      uint8_t note = track->chordPitchFinal[v];
      int cents = note == EMPTY_VALUE_8 ? 6000 :
        (project->linearPitch ? project->pitchTable.values[note] : (note + 12) * 100) + track->note.fineOffset + pitch;
      voices[v]->configure(instrument->type, &configured, cents, gain / track->chordVoiceCount);
    }
  }
}

int chipnomadQueueFourOpPreview(ChipNomadState* state,int track,InstrumentType type,const InstrumentFourOp* patch){
  if(!state||!state->audioCommands||track<0||track>=PROJECT_MAX_TRACKS||!isFourOp(type))return 0;
  if (patch) prepareNativePreview(state, state->fourOpPreview, 4);
  return state->audioCommands->pushCommand(15,track,patch?1:0,int(type),0,nullptr,nullptr,nullptr,nullptr,nullptr,patch);
}
static void updateSimpleChipVoices(ChipNomadState* state) {
  if (!state->simpleChipVoices[0][0]) return;
  auto* project = &state->audioProject;
  auto* playback = &state->playbackState;
  for (int t = 0; t < voiceOwnerLimit(state); ++t) {
    if (!voiceOwnerValid(state, t)) continue;
    auto* track = voiceOwnerState(state, t); auto* voices = state->simpleChipVoices[t];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 || !isSimpleChip(project->instruments[track->note.instrument].type)) {
      for (int v = 0; v < CHORD_MAX_VOICES; ++v) voices[v]->kill();
      continue;
    }
    auto* instrument = &project->instruments[track->note.instrument];
    float gain = phraseGain(playback, track, instrument); int pitch = 0;
    for (auto& mod : track->note.modulation) {
      if (!mod.modulation) continue;
      if (mod.modulation->destination == 1) {
        float value = playbackModScaleToRange(mod.outValue, 255) / 255.0f;
        gain = modulationIsAdditive(mod.modulation->type) ? gain + value : value;
      } else if (mod.modulation->destination == 2) pitch += playbackModScaleToRange(mod.outValue, 1200);
    }
    InstrumentSimpleChip configured=instrument->chip.simpleChip;
    configured.mode=nativeControlValue(track,instrument,genericModChipMode);
    if(instrument->type==InstrumentType::SegaPSG)configured.noiseRate=nativeControlValue(track,instrument,genericModChipNoiseRate);
    if(instrument->type==InstrumentType::GBNoise){configured.noiseDivisor=nativeControlValue(track,instrument,genericModChipNoiseDivisor);configured.noiseShift=nativeControlValue(track,instrument,genericModChipNoiseShift);}
    if(instrument->type==InstrumentType::GBPulse){configured.sweepPeriod=nativeControlValue(track,instrument,genericModChipSweepPeriod);configured.sweepShift=nativeControlValue(track,instrument,genericModChipSweepShift);configured.sweepNegate=nativeControlValue(track,instrument,genericModChipSweepDirection);}
    if(instrument->type!=InstrumentType::SegaPSG){configured.envelopeInitial=nativeControlValue(track,instrument,genericModChipEnvelopeInitial);configured.envelopePeriod=nativeControlValue(track,instrument,genericModChipEnvelopePeriod);configured.envelopeIncrease=nativeControlValue(track,instrument,genericModChipEnvelopeDirection);}

    int attack=configured.attack,decay=configured.decay,sustain=configured.sustain,release=configured.release,shape=configured.envelopeShape,triggerDecay=0,triggerColor=0;
    if(track->note.fx[fxEAT].isOn)attack=track->note.fx[fxEAT].fxValue;
    if(track->note.fx[fxEDC].isOn)decay=track->note.fx[fxEDC].fxValue;
    if(track->note.fx[fxESU].isOn)sustain=track->note.fx[fxESU].fxValue;
    if(track->note.fx[fxERL].isOn)release=track->note.fx[fxERL].fxValue;
    if(track->note.fx[fxESH].isOn)shape=track->note.fx[fxESH].fxValue;
    applyVoicePostModulations(track,instrument->type,&attack,&decay,&sustain,&release,&shape,&triggerDecay,&triggerColor);
    configured.attack=attack;configured.decay=decay;configured.sustain=sustain;configured.release=release;configured.envelopeShape=shape;
    for (int v = 0; v < track->chordVoiceCount; ++v) {
      uint8_t note = track->chordPitchFinal[v];
      int cents = note == EMPTY_VALUE_8 ? 6000 :
        (project->linearPitch ? project->pitchTable.values[note] : (note + 12) * 100) + track->note.fineOffset + pitch;
      voices[v]->configure(instrument->type, &configured, cents, gain / track->chordVoiceCount);
    }
  }
}

int chipnomadQueueSimpleChipPreview(ChipNomadState* state,int track,InstrumentType type,const InstrumentSimpleChip* patch){
  if(!state||!state->audioCommands||track<0||track>=PROJECT_MAX_TRACKS||!isSimpleChip(type))return 0;
  if (patch) prepareNativePreview(state, state->simpleChipPreview, 2);
  return state->audioCommands->pushCommand(13,track,patch?1:0,int(type),0,nullptr,nullptr,nullptr,patch);
}

static void updateDX7Voices(ChipNomadState* state) {
  if (!state->dx7Voices[0][0]) return;
  auto* project = &state->audioProject;
  auto* playback = &state->playbackState;
  for (int t = 0; t < voiceOwnerLimit(state); ++t) {
    if (!voiceOwnerValid(state, t)) continue;
    auto* track = voiceOwnerState(state, t); auto* voices = state->dx7Voices[t];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 || project->instruments[track->note.instrument].type!=InstrumentType::DX7) {
      for (int v = 0; v < CHORD_MAX_VOICES; ++v) voices[v]->kill();
      continue;
    }
    auto* instrument = &project->instruments[track->note.instrument];
    const auto levels = nativeFMGainPitch(playback, track, instrument);
    float gain = levels.gain; int pitch = levels.pitch;
    auto configured=instrument->chip.dx7;
    configureFMAmp(configured.amp,track,instrument->type);
    configureOperatorLevels(configured.tone,track,instrument);
    if(nativeControlActive(track,instrument,genericModFMFeedback))configured.tone.feedback=nativeControlValue(track,instrument,genericModFMFeedback)+1;
    for (int v = 0; v < track->chordVoiceCount; ++v) {
      uint8_t note = track->chordPitchFinal[v];
      int cents = note == EMPTY_VALUE_8 ? 6000 :
        (project->linearPitch ? project->pitchTable.values[note] : (note + 12) * 100) + track->note.fineOffset + pitch;
      voices[v]->configure(&configured, cents, gain / track->chordVoiceCount);
    }
  }
}

int chipnomadQueueDX7Preview(ChipNomadState* state,int track,const InstrumentDX7* patch) {
  if(!state||!state->audioCommands||track<0||track>=PROJECT_MAX_TRACKS||(patch&&!validDX7(*patch)))return 0;
  if (patch) prepareNativePreview(state, state->dx7Preview, 16);
  return state->audioCommands->pushCommand(14,track,patch?1:0,0,0,nullptr,nullptr,nullptr,nullptr,patch);
}

static void updateSIDVoices(ChipNomadState* state) {
  if (!state->sidVoices[0][0]) return;
  auto* project = &state->audioProject;
  auto* playback = &state->playbackState;
  for (int t = 0; t < voiceOwnerLimit(state); ++t) {
    if (!voiceOwnerValid(state, t)) continue;
    auto* track = voiceOwnerState(state, t); auto* voices = state->sidVoices[t];
    if (!voices[0]) continue;
    if (track->note.instrument == EMPTY_VALUE_8 || project->instruments[track->note.instrument].type!=InstrumentType::SID) {
      for (int v = 0; v < CHORD_MAX_VOICES; ++v) voices[v]->kill();
      continue;
    }
    auto* instrument = &project->instruments[track->note.instrument];
    float gain = phraseGain(playback, track, instrument); int pitch = 0;
    for (auto& mod : track->note.modulation) {
      if (!mod.modulation) continue;
      if (mod.modulation->destination == 1) {
        float value = playbackModScaleToRange(mod.outValue, 255) / 255.0f;
        gain = modulationIsAdditive(mod.modulation->type) ? gain + value : value;
      } else if (mod.modulation->destination == 2) pitch += playbackModScaleToRange(mod.outValue, 1200);
    }
    auto configured=instrument->chip.sid;
    // Keep full native precision unless this control actually has an FX/mod override.
    auto changed=[&](int g){const auto* d=instrumentNativeModDestination(instrument->type,g);
      if(track->note.fx[d->fx].isOn)return true;
      for(const auto& m:track->note.modulation)if(m.modulation&&instrumentGenericModDestination(instrument->type,m.modulation->destination)==g)return true;
      return false;
    };
    auto* value=configured.value;
    if(changed(genericModSIDPulse))value[sidPulse]=(nativeControlValue(track,instrument,genericModSIDPulse)*4095+127)/255;
    if(changed(genericModSIDCutoff))value[sidCutoff]=(nativeControlValue(track,instrument,genericModSIDCutoff)*2047+127)/255;
    if(changed(genericModSIDMacroRate))value[sidMacroRate]=std::max(1,nativeControlValue(track,instrument,genericModSIDMacroRate));
    value[sidResonance]=nativeControlValue(track,instrument,genericModSIDResonance);
    value[sidWave]=std::max(1,nativeControlValue(track,instrument,genericModSIDWave));
    value[sidFilterMode]=nativeControlValue(track,instrument,genericModSIDFilterMode);
    value[sidRing]=nativeControlValue(track,instrument,genericModSIDRing);
    value[sidSync]=nativeControlValue(track,instrument,genericModSIDSync);
    value[sidAttack]=nativeControlValue(track,instrument,genericModSIDAttack);
    value[sidDecay]=nativeControlValue(track,instrument,genericModSIDDecay);
    value[sidSustain]=nativeControlValue(track,instrument,genericModSIDSustain);
    value[sidRelease]=nativeControlValue(track,instrument,genericModSIDRelease);
    value[sidPartnerRatio]=std::max(1,nativeControlValue(track,instrument,genericModSIDPartner));
    for (int v = 0; v < track->chordVoiceCount; ++v) {
      uint8_t note = track->chordPitchFinal[v];
      int cents = note == EMPTY_VALUE_8 ? 6000 :
        (project->linearPitch ? project->pitchTable.values[note] : (note + 12) * 100) + track->note.fineOffset + pitch;
      voices[v]->configure(&configured, cents, gain / track->chordVoiceCount);
    }
  }
}

int chipnomadQueueMonkPreview(ChipNomadState* state, int track, const InstrumentMonk* patch) {
  if (!state || !state->audioCommands || track < 0 || track >= PROJECT_MAX_TRACKS) return 0;
  if (patch && !state->monkPreview->initialized()) return 0;
  return state->audioCommands->pushCommand(19, track, patch ? 1 : 0, 0, 0,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, patch);
}

int chipnomadQueueSIDPreview(ChipNomadState* state,int track,const InstrumentSID* patch){
 if(!state||!state->audioCommands||track<0||track>=PROJECT_MAX_TRACKS||(patch&&!validSID(*patch)))return 0;
 if (patch) prepareNativePreview(state, state->sidPreview, 1);
 return state->audioCommands->pushCommand(16,track,patch?1:0,0,0,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,patch);
}
