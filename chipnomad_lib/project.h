#ifndef __CHIPNOMAD_LIB__PROJECT_H__
#define __CHIPNOMAD_LIB__PROJECT_H__

#include "drift.h"
#include "sample_cut.h"
#include <stdio.h>
#include <stdint.h>
#include "project_instruments.h"
#include "project_constants.h"
#include "insert_fx.h"

// Song data structures

// FX

enum FX : FXId {
  // Sequencer FX
  fxARP, // Arpeggio
  fxARC, // Arpeggio config
  fxPVB, // Pitch vibrato
  fxPBN, // Pitch bend
  fxPSL, // Pitch slide (portamento)
  fxPIT, // Pitch - steps/semitones (relative)
  fxFIN, // Pitch fine (relative)
  fxPRD, // Period (relative)
  fxVOL, // Volume (relative)
  fxVSL, // Volume slide
  fxRET, // Retrigger
  fxDEL, // Delay
  fxOFF, // Off
  fxKIL, // Kill note
  fxTIC, // Table speed
  fxTBL, // Set instrument table
  fxTBX, // Set aux table
  fxTHO, // Table hop
  fxTXH, // Aux table hop
  fxGRV, // Track groove
  fxGGR, // Global groove
  fxHOP, // Hop
  fxSNG, // Song hop
  fxPRO, // Probability, 00-64 = 0-100%
  fxMOD, // Modulo, high nibble A on low nibble B
  fxSPD, // Persistent per-track clock ratio, 00-10

  // Modulation FX
  fxM1A, // Modulation 1 amount (relative)
  fxM11, // Modulation 1, parameter 1 (relative)
  fxM12, // Modulation 1, parameter 2 (relative)
  fxM13, // Modulation 1, parameter 3 (relative)
  fxM14, // Modulation 1, parameter 4 (relative)
  fxM2A, // Modulation 2 amount (relative)
  fxM21, // Modulation 2, parameter 1 (relative)
  fxM22, // Modulation 2, parameter 2 (relative)
  fxM23, // Modulation 2, parameter 3 (relative)
  fxM24, // Modulation 2, parameter 4 (relative)
  fxM3A, // Modulation 3 amount (relative)
  fxM31, // Modulation 3, parameter 1 (relative)
  fxM32, // Modulation 3, parameter 2 (relative)
  fxM33, // Modulation 3, parameter 3 (relative)
  fxM34, // Modulation 3, parameter 4 (relative)
  fxM4A, // Modulation 4 amount (relative)
  fxM41, // Modulation 4, parameter 1 (relative)
  fxM42, // Modulation 4, parameter 2 (relative)
  fxM43, // Modulation 4, parameter 3 (relative)
  fxM44, // Modulation 4, parameter 4 (relative)

  // AY FX
  // Common AY FX (used in 1+ AY instrument types):
  fxAYM, // AY Mixer settting
  fxERT, // Envelope phase retrigger
  fxNOI, // Noise (relative)
  fxNOA, // Noise (absolute)
  fxEAU, // Auto-env setting
  fxTNN, // Tone specific note
  fxTNP, // Tone pitch (relative)
  fxTNF, // Tone fine (relative)
  fxTRT, // Tone phase retrigger
  fxENN, // Envelope specific note
  fxENP, // Envelope pitch (relative)
  fxENF, // Envelope fine (relative)
  // AY Classic instrument (AY1):
  fxEVB, // Envelope vibrato
  fxEBN, // Envelope bend
  fxESL, // Envelope slide (portamento)
  fxENT, // Envelope note
  fxEPT, // Envelope period (relative)
  fxEPL, // Envelope period L
  fxEPH, // Envelope period H
  // AY Plus instrument (AY2):
  fxSFT, // Software oscillator type
  fxSFN, // Software oscillator specific note
  fxSFP, // Software oscillator pitch (relative)
  fxSFF, // Software oscillator fine (relative)
  fxSRT, // Software oscillator phase retrigger
  fxSFM, // Software oscillator FM depth (relative)
  fxPWM, // Software oscillator pulse width (relative)
  fxSPL, // Software oscillator pulse low
  fxSWT, // Software oscillator wavetable index (relative)
  // AY Sample instrument (AYSample):
  fxSMS, // Sample start position

  // Braids FX (absolute)
  fxBMD, // Model
  fxBTM, // Timbre
  fxBCL, // Color
  fxBCF, // Filter cutoff
  fxBRS, // Filter resonance

  // PCM Sample FX (absolute)
  fxSPT, // Pitch
  fxSST, // Start
  fxSEN, // End
  fxSVL, // Volume
  fxSCF, // Filter cutoff
  fxSRS, // Filter resonance

  // Plaits FX (absolute)
  fxPMD, // Engine/model
  fxPHA, // Harmonics
  fxPTM, // Timbre
  fxPMO, // Morph
  fxPAX, // Aux mix
  fxPCF, // Filter cutoff
  fxPRS, // Filter resonance
  // TODO: FM FX

  // TODO: SID FX

  // PCM Sample FX added after existing values to preserve project files.
  fxSSP, // Speed
  fxSLP, // Loop mode

  // 2xSCWF FX (absolute)
  fxSDT, // Detune
  fxSMX, // Oscillator mix
  fxSCF2, // Filter cutoff
  fxSRS2, // Filter resonance

  // BYOWTBL FX (absolute)
  fxBIA, // Table A index
  fxBIB, // Table B index

  // Persistent per-track engine parameter glide. Appended to preserve project FX IDs.
  fxSLE,

  // Per-track sends and unified voice-post envelope controls.
  fxRSN, fxDSN, fxEAT, fxEDC, fxESU, fxERL, fxESH, fxTDC, fxTCL,

  // aChChid FX. Appended to preserve project FX IDs.
  fxASL,
  fxADC, // Decay
  fxAAC, // Accent
  fxATM, // Braids timbre
  fxACL, // Braids color
  fxACF, // 303 filter cutoff
  fxARS, // 303 filter resonance
  fxAEM, // 303 envelope modulation

  // DrumSynth FX. Appended to preserve project FX IDs.
  fxDMD, // Engine
  fxDDC, // Decay
  fxDTO, // Tone
  fxDSW, // Sweep
  fxDNO, // Noise
  fxDFM, // FM
  fxDDR, // Drive
  fxDCF, // Filter cutoff
  fxDRS, // Filter resonance

  // MME FX. Appended to preserve project FX IDs.
  fxMMD, // Model
  fxMWV, // Waves
  fxMIN, // Interval
  fxMAM, // Amount
  fxMFL, // Flow
  fxMFB, // Feedback
  fxMSH, // Shaper
  fxMCF, // Filter cutoff
  fxMRS, // Filter resonance

  // Sintered FX. Appended to preserve project FX IDs.
  fxSMDL, // Model
  fxSDC, // Decay
  fxSMD, // Mod
  fxSA, // A
  fxSB, // B
  fxSMO, // Motion
  fxSC, // C
  fxSCF3, // Filter cutoff
  fxSRS3, // Filter resonance

  // Global scale automation. Appended to preserve project FX IDs.
  fxSCL,

  // Per-row chord voicing. Appended to preserve project FX IDs.
  fxCRD,

  // Alias for PCM sample start. Appended to preserve project FX IDs.
  fxSTA,

  // MIDI Out: send a CC whose number is set per-instrument (see
  // InstrumentMidi's ccNumber[]). Appended to preserve project FX IDs.
  // Values formerly used by PD stay reserved for file compatibility.
  fxMC1 = fxSTA + 9, fxMC2, fxMC3, fxMC4,

  // aChChid tie. Appended to preserve project FX IDs.
  fxATY,

  // Track insert addresses: appended; existing and reserved IDs remain stable.
  fxF11, fxF12, fxF13, fxF14, fxF15, fxF16, fxF17, fxF18, fxF21, fxF22, fxF23, fxF24, fxF25, fxF26, fxF27, fxF28,

  // Sample slice select: plays the numbered slice regardless of the note.
  // Appended to preserve project FX IDs.
  fxSLI,

  // Native tone controls append IDs to preserve existing projects.
  fxFBR, fxFFB,
  fxCMD, fxCNR, fxCND, fxCNS, fxCSP, fxCSS, fxCSD, fxCEI, fxCEP, fxCED,
  fxFO1, fxFO2, fxFO3, fxFO4, fxFO5, fxFO6,
  fxSCP, fxSCT, fxSRN, fxSWV, fxSFTY, fxSMR, fxSRG, fxSSY,
  fxFET, fxFTD, fxFDT, fxFHR, fxFLR, fxFLD,
  fxSAT, fxSDE, fxSSU, fxSRL, fxSPR,
  // Absolute native output levels. Earlier personal command IDs are retired.
  fxOL1, fxOL2, fxOL3, fxOL4, fxOL5, fxOL6,
  fxFBK,
  // Direct FM parameter IDs are also used by fixed-operator modulation.
  // Leave the removed selector ID unassigned; keep saved command IDs stable.
  fxOAR = fxFBK + 2, fxODR, fxOSR, fxORR, fxOSL, fxODT, fxOMU, fxOFI, fxOFM, fxOE1, fxOE2, fxOE4,
  fxLFR, fxLAD, fxLPD, fxLAS, fxLPS, fxLEN,
  // Absolute panorama controls. Appended to preserve project FX IDs.
  fxPAN, // Instrument pan
  fxTPN, // Track pan
  // Append only: saved FX identifiers remain stable.
  fxFPT, fxFVL, fxFPN, fxFCF, fxFRS, fxFAT, fxFDC, fxFRL,
  fxFHD, fxFSU,

  // MONK native controls, appended without changing existing song IDs.
  fxMUV, fxMDT, fxMVS, fxMDM, fxMDR, fxMLV,

  // Random slice / random note lane FX, appended without changing
  // existing song IDs.
  fxRNS, // Sample FX: random slice selection
  fxRNN, // Sequencer FX: random note

  // Sample loop start (relative). Appended to preserve project FX IDs.
  fxLST, // Sample FX: loop start offset (relative)

  // Layer lane tuning and level. Appended to preserve project FX IDs.
  fxL1C, fxL1V, fxL2C, fxL2V, fxL3C, fxL3V,

  fxEUC, // Looping Euclidean retrigger over phrase rows
  fxREP, fxRTO, // Per-column repeat and repeat limit

  // Bass808 FX.  Appended to preserve project FX IDs.
  // NOTE: filter cutoff/resonance use the B80 prefix because the
  // shorter B-prefixed names are already taken by Braids (fxBCF,
  // fxBRS).  Their 3-character display labels can still be "BCF"/
  // "BRS" because each InstrumentType's FX list is its own group.
  fxBWF, // Bass808 main waveform
  fxBSW, // Bass808 sub waveform (0=off, 1..4 picker)
  fxBSL, // Bass808 sub level
  fxBDR, // Bass808 drive
  fxGLD, // Bass808 glide time (per-row portamento)
  fxB80CF, // Bass808 filter cutoff
  fxB80RS, // Bass808 filter resonance

  fxBEG, fxEND, // Per-column parameter transition and target
  fxMRT, fxMKL,
  fxNTH, // Nth phrase/table loop condition
  fxMLG, fxMLN, // MIDI Out legato and note length

  // Keep existing parameter and ADSR command IDs; append the extra selected slots.
  fxCLP1, fxCLP2, fxCLP3, fxCLP4, fxCLP5, fxCLP6, fxCLP7, fxCLP8,
  fxCLP9, fxCLP10, fxCLP11, fxCLP12,
  fxCLP13, fxCLP14, fxCLP15, fxCLP16,

  // Total count - must be last
  fxTotalCount
};

static_assert(fxF28 - fxF11 == 15, "Contiguous insert commands");
static_assert(fxCLP8 - fxCLP1 == CLAP_SELECTED_PARAMETER_COUNT - 1, "Contiguous CLAP commands");
static_assert(fxCLP12 - fxCLP1 == CLAP_SELECTED_PARAMETER_COUNT + 3, "Contiguous CLAP ADSR commands");

inline FXId clapParameterFX(int slot) {
  return (FXId)(slot < CLAP_SELECTED_PARAMETER_COUNT ? fxCLP1 + slot :
    fxCLP13 + slot - CLAP_SELECTED_PARAMETER_COUNT);
}

struct NativeFXInfo {
  int maximum;
  int preset;
  bool relative;
  int minimum = 0;
  const char* label = nullptr;
};
bool instrumentNativeFXInfo(const Instrument* instrument, int fx, NativeFXInfo* info, int op = 0);
bool instrumentDirectFMInfo(const Instrument* instrument, int fx, NativeFXInfo* info, int op = 0);
const char* directFMName(int fx);
int instrumentFMOperatorCount(const Instrument* instrument);

enum ScalePreset : uint8_t {
  scaleChromatic,
  scaleMajor,
  scaleMinor,
  scaleDorian,
  scalePhrygian,
  scaleLydian,
  scaleMixolydian,
  scaleLocrian,
  scaleMajorPentatonic,
  scaleMinorPentatonic,
  scaleBlues,
  scaleWholeTone,
  scaleCustom,
  scalePresetCount
};

const char* scalePresetName(ScalePreset preset);
uint16_t scalePresetMask(ScalePreset preset);
uint8_t scaleQuantizeNote(uint8_t note, uint8_t root, uint16_t mask, uint16_t pitchCount);
uint8_t scaleSnapNoteUp(uint8_t note, uint8_t root, uint16_t mask, uint16_t pitchCount);

struct FXName {
  FXId fx;
  char name[4];
};

struct FXGroup {
  const char* name;              // Group name (e.g., "Sequencer FX")
  FXName* fxList;                // Array of FX in this group
  int count;                     // Number of FX in this group
  int columns;                   // Number of columns for grid layout (default 8)
  InstrumentType instType;  // InstrumentType::none for non-instrument groups
};

extern FXName fxNames[fxTotalCount]; // All names
extern FXGroup fxGroups[]; // FX groups
extern int fxGroupCount; // Number of FX groups

// Chips

enum class ChipType {
  AY = 0,
  totalCount,
};

enum class StereoModeAY : uint8_t {
  ABC,
  ACB,
  BAC,
};

struct ChipSetupAY {
  int clock;
  uint8_t isYM;
  StereoModeAY stereoMode;
  uint8_t stereoSeparation;
  uint8_t pwmFullRange; // 0 = 16 steps (hardware accurate), 1 = 256 steps (extended precision)
};

union ChipSetup {
  ChipSetupAY ay;
};

// Tables

struct FXCell {
  FXId command;
  uint8_t value;
  // Indexed access is retained temporarily for the column-oriented UI.
  struct Component {
    FXCell* cell;
    bool isCommand;
    operator int() const { return isCommand && cell->command == FX_ID_EMPTY ? EMPTY_VALUE_8 : (isCommand ? cell->command : cell->value); }
    Component& operator=(FXId v) {
      if (isCommand) cell->command = v;
      else cell->value = (uint8_t)v;
      return *this;
    }
  };
  Component operator[](int index) { return {this, index == 0}; }
  FXId operator[](int index) const { return index == 0 ? command : value; }
};

struct TableRow {
  uint8_t pitchFlag;
  uint8_t pitchOffset;
  uint8_t volume;
  FXCell fx[4];
};

enum class TableRetriggerMode : uint8_t { instrument, phrase, chain, free };

struct Table {
  TableRetriggerMode retriggerMode;
  TableRow rows[16];
};

// Grooves

struct Groove {
  uint8_t speed[16];
};

// Phrases

struct StepEQ {
  uint16_t hz[3];
  int8_t gain[3]; // half dB
  uint8_t bypass;
  uint8_t q[3]; // Zero uses the original bandwidth for this band.
};

// Source is 1..tracks, zero disconnects. Recovery indexes 1/4 to 4 beats.
struct InteractionLink {
  uint8_t source, amount, recovery, activity;
  enum Decision : uint8_t { noDecision, played, rest, needTwo };
  bool operator==(const InteractionLink& other) const {
    return source==other.source && amount==other.amount && recovery==other.recovery && activity==other.activity;
  }
};

// Independent of the original tracker quantizer. Zero means free pitch.
// Custom bits are intervals from root, not absolute pitch classes.
struct EvolveKey {
  enum Scale : uint8_t { Free, Chromatic, Major, Minor, MajorPent, MinorPent, Blues, Custom };
  uint8_t root, scale;
  uint16_t mask;
  bool operator==(const EvolveKey& b) const {
    return root==b.root && scale==b.scale && mask==b.mask;
  }
  bool operator!=(const EvolveKey& b) const { return !(*this==b); }
  bool valid() const {
    return root<12 && scale<=Custom && (scale==Custom ? mask && mask<=4095:mask==0);
  }
  ScalePreset preset() const {
    static constexpr ScalePreset choices[]={scaleChromatic,scaleChromatic,scaleMajor,scaleMinor,
      scaleMajorPentatonic,scaleMinorPentatonic,scaleBlues,scaleCustom};
    return choices[scale<=Custom ? scale:0];
  }
  uint16_t degrees() const { return scale==Custom ? mask:scalePresetMask(preset()); }
};

struct GrooveSettings {
  // 0 inherits. 50..75 are sixteenths, 150..175 are eighths.
  uint8_t global, track[PROJECT_MAX_TRACKS];
  uint8_t masterBypass;
  DriftSettings drift[PROJECT_MAX_TRACKS];
  DriftLink links[PROJECT_MAX_TRACKS];
  InteractionLink interaction[PROJECT_MAX_TRACKS];
  EvolveKey pitchKey; // shared project key, included in preview and undo
  // Independent of Drift. A source may drive several targets but cannot
  // itself be a target. This also excludes self-links and all cycles.
  bool canInteract(int target,int source,int count) const {
    if (count>PROJECT_MAX_TRACKS || target<0 || target>=count || source<1 ||
        source>count || target+1==source || interaction[source-1].source) return false;
    for (int i=0;i<count;++i) if (interaction[i].source==target+1) return false;
    return true;
  }
  bool canFollow(int track,int source,int tracks) const {
    if (tracks>PROJECT_MAX_TRACKS || track<0 || track>=tracks || source<1 ||
        source>tracks || source==track+1 || links[source-1].source) return false;
    for (int i=0;i<tracks;++i) if (links[i].source==track+1) return false;
    return true;
  }
};

// Fixed note values, independent of any Evolve clock, seed or source phrase.
// Keep the level entering the instrument for accents, Age and inheritance.
// The editable Volume column shows the rounded result of the per-hit trim.
struct StepDynamics {
  // CCT 46 reuses the same storage for tempo-relative timing. The tag
  // keeps old offsets absolute and the size of every audio snapshot fixed.
  int32_t micros; // microseconds unless wideTiming == beatTiming
  uint16_t gain; // fraction of 65535, zero means unity
  uint8_t input;
  uint8_t rest;
  uint16_t startMicros; // Frozen sample offset from the resolved slice start.

  int16_t pitchCents; // Frozen detune, applied after slice selection.

  // Printed Memory attenuates the voice after Interaction has read the hit.
  // Zero reuses gain, including all projects predating CCT 31.
  uint16_t sourceGain;
  uint8_t wideTiming; // 0 legacy, 1 absolute extended, 2 beat-relative
  static constexpr uint8_t beatTiming=2;
  static constexpr int oneBeat=2000000; // exactly represents 1/128 and decimal input
  static int beatUs(int units,float rate) {
    const double us=units*(24000000./oneBeat)/(rate>1.f ? rate:1.f);
    return int(us+(us<0 ? -.5:.5));
  }
  int timingUs(float rate) const {
    return wideTiming==beatTiming ? beatUs(micros,rate):micros;
  }
  SampleCut cut;  // A printed decision, independent of Evolve bypass.
  SampleCut held; // Latest heard decision for a frozen source row.
  void resetStart() { cut={}; held={}; startMicros=0; }
  static constexpr int maxMicros=20000000;

  bool any() const { return micros || gain || rest || startMicros || pitchCents || cut.valid() || held.valid(); }
  int level() const {
    const int v=(uint32_t(input)*gain+32767u)/65535u;
    return v ? v:1;
  }
  void clearGain() { input=0; gain=0; sourceGain=0; }
};

struct PhraseRow {
  uint8_t note;
  uint8_t instrument;
  // Phrase volume is 00-7F; FFFF means an omitted/inherited volume in memory.
  uint16_t volume;
  FXCell fx[3];
  StepEQ noteEQ;
  uint8_t swing;
  int8_t timing; // Optional AMBR offset in engine ticks.
  StepDynamics dynamics;
  bool hasTrim() const { return dynamics.gain && dynamics.input && volume==dynamics.level(); }
  float trim() const { return hasTrim() ? dynamics.gain/65535.f:1.f; }
  float sourceTrim() const {
    return dynamics.sourceGain && hasTrim() ? dynamics.sourceGain/65535.f:trim();
  }
  void setLevel(uint16_t value) { volume=value; dynamics.clearGain(); }
};

// Short, printable labels travel with the referenced music and its Undo snapshot.
constexpr int ARRANGEMENT_NAME_SIZE = 16;
constexpr int PHRASE_STEPS = 128;
constexpr int DEFAULT_STEPS = 16;

// Value storage keeps edits, Undo and playback snapshots independent. The
// audio thread never allocates or releases a row. Zero-initialized legacy
// objects have the default length until explicitly initialized.
// Shared by the real-time player and file export. Only adjacent Continue
// cycles of the same size can inherit an offset. Zero means no incoming phase.
struct CyclePhase {
  uint8_t period, offset;
};

struct StepMask {
  uint64_t bits[2];
  constexpr StepMask(uint64_t low=0) : bits{low,0} {}
  static StepMask single(int i) {
    StepMask m;
    if (unsigned(i)<PHRASE_STEPS) m.bits[i/64]=uint64_t(1)<<(i%64);
    return m;
  }
  bool has(int i) const {
    return unsigned(i)<PHRASE_STEPS && (bits[i/64] & (uint64_t(1)<<(i%64)));
  }
  explicit operator bool() const { return bits[0] || bits[1]; }
  bool operator==(StepMask b) const { return bits[0]==b.bits[0] && bits[1]==b.bits[1]; }
  bool operator!=(StepMask b) const { return !(*this==b); }
  uint64_t operator&(uint64_t low) const { return bits[0]&low; }
  StepMask& operator|=(StepMask b) { bits[0]|=b.bits[0]; bits[1]|=b.bits[1]; return *this; }
  StepMask& operator^=(StepMask b) { bits[0]^=b.bits[0]; bits[1]^=b.bits[1]; return *this; }
};

// Keep the full editing range separate from the selected, written notes.
struct FillSettings {
  StepMask range;
  uint8_t extra,ghost,low,high,existing; // 0 repeats, 1 borrows a written hit in the selection
  // Mutation is shared by Existing and Scale. Existing alone keeps CCT 40.
  uint8_t mutation,every,returnPercent;
  // Scale keeps the Repeat source and chooses an interval separately.
  uint8_t scaleRange,scaleWide,scaleRelative; // 0 (off) or 2, 5, 7, 12 semitones
  // CCT 43. Zero retains Current and its exact gap ordering.
  enum : uint8_t { Current=0, Auto=1, Manual=2 };
  uint8_t rhythm; // Auto or Manual + zero-based rotation (0..127)
  uint8_t scaleConnect; // CCT 45. Prefer a scale step towards the next written hit.
  static bool validRange(int n) { return n==2 || n==5 || n==7 || n==12; }
  bool operator==(const FillSettings& b) const {
    return range==b.range && extra==b.extra && ghost==b.ghost && low==b.low && high==b.high &&
           existing==b.existing && mutation==b.mutation && every==b.every && returnPercent==b.returnPercent &&
           scaleRange==b.scaleRange && scaleWide==b.scaleWide && scaleRelative==b.scaleRelative &&
           rhythm==b.rhythm && scaleConnect==b.scaleConnect;
  }
};

// Shared by every reference to this phrase. Runtime time belongs to the player.
// Keep a fixed-width, trivially copyable mask for Undo and audio snapshots.
struct EvolveSettings {
  uint32_t mask[4];
  uint16_t seed;
  uint8_t velocity; // dynamic contrast, 0 keeps the original level, 100 allows a 1% floor
  uint8_t duration; // log2 bars, 0..8
  uint8_t recovery; // 0 holds, 1..9 returns in 1..256 bars
  uint8_t bypass;   // preview only
  uint8_t timing;   // milliseconds or a beat division index
  uint8_t activity; // percent of selected hits resting at peak, 0..100
  // Values 0 and 1 retain the layout and semantics of the former Follow flag.
  enum ActivityMode : uint8_t { Weakest, FollowVelocity, RestRandom, RestRotate, RestWander, RestWave };
  uint8_t activityMode;
  uint8_t frozen;
  uint8_t startMs; // Maximum skip for Sample Start, 0..50 ms.
  uint32_t frozenTick; // exact Evolve time, including completed cycles and direction
  enum Direction : uint8_t { Both, Up, Down };
  uint16_t pitchCents; // Per-attack maximum, zero keeps the original playback rate.
  uint8_t pitchDirection;
  uint8_t semitones;
  uint8_t memory, healing; // attenuation 0..75%, log2 missed turns to heal
  uint8_t heldLoad[PHRASE_STEPS]; // 0..240 per source hit, only when frozen
  // Zero preserves the original curve and row numbering through CCT 31.
  enum VelocityMode : uint8_t { Classic, Rotate, Wander, Random, AccentBeat, AccentOffbeat, AccentGroups };
  static bool accentMode(int mode) { return mode>=AccentBeat && mode<=AccentGroups; }
  bool accent() const { return velocity && accentMode(velocityMode); }
  uint8_t velocityMode;
  // Zero keeps the original curve and single-tick reservations through CCT 32.
  enum TimingMode : uint8_t { Legacy, Turn, Scatter, Roam, Wave, Together };
  enum TimingDirection : uint8_t { Either, Ahead, Behind };
  uint8_t timingMode, timingDirection, timingBeats;
  // Same five motion IDs as Timing. Legacy (0) ignores project keys.
  uint8_t pitchMode, ownKey;
  EvolveKey pitchKey;
  StartPattern range;
  BeatSource beats[PROJECT_MAX_INSTRUMENTS];
  uint32_t protectedRows[4];
  uint8_t buildActivity;
  FillSettings fill;
  // Retain the Thin/Build amount and protection while auditioning Fill.
  bool filling() const { return activity && fill.extra; }
  bool protectedHit(int i) const {
    return unsigned(i)<PHRASE_STEPS && (protectedRows[i/32] & (1u<<(i%32)));
  }
  void protect(int i,bool on) {
    if (unsigned(i)>=PHRASE_STEPS) return;
    if (on && selected(i)) protectedRows[i/32]|=1u<<(i%32);
    else protectedRows[i/32]&=~(1u<<(i%32));
  }
  bool hasProtection() const {
    return protectedRows[0] || protectedRows[1] || protectedRows[2] || protectedRows[3];
  }
  bool needsActivity38() const {
    return activity && (activityMode>FollowVelocity || buildActivity || hasProtection());
  }
  uint32_t beatStamp() const {
    if (!range.grid) return 0;
    uint32_t h=2166136261u;
    for (const auto& b:beats) {
      h=(h^b.source)*16777619u;
      h=(h^b.first)*16777619u;
      h=(h^b.milliBpm)*16777619u;
    }
    return h ? h:1;
  }
  bool starts() const { return startMs || range.active(); }
  EvolveKey fillKey(EvolveKey global) const { return ownKey ? pitchKey:global; }
  EvolveKey key(EvolveKey global) const {
    return !pitchMode ? EvolveKey{}:fillKey(global);
  }
  static constexpr int legacyTimingMs=30;
  static constexpr int maxBeatIndex=6;
  float timingLimitMs(float rate) const {
    return timingBeats && timing && timing<=maxBeatIndex ?
      (750.f*(1u<<(timing-1)))/(rate>=1.2f ? rate:1.2f):float(timing);
  }
  static constexpr int maxMemory=75;
  static constexpr int maxPitch=1200;
  static constexpr int maxTimingMs=250;
  bool enabled() const { return velocity || timing || activity || starts() || pitchCents || memory; }
  float memoryGain(float load) const { return bypass ? 1.f:1.f-load*(memory*.01f); }
  bool followsVelocity() const { return activity && velocity && activityMode==FollowVelocity; }
  uint32_t timeAt(uint32_t ticks) const { return frozen ? frozenTick:ticks; }

  bool selected(int i) const {
    return unsigned(i)<PHRASE_STEPS && (mask[i/32] & (1u<<(i%32)));
  }
  bool any() const { return mask[0] || mask[1] || mask[2] || mask[3]; }
  void select(int i,bool on) {
    if (unsigned(i)>=PHRASE_STEPS) return;
    if (on) mask[i/32]|=1u<<(i%32);
    else { mask[i/32]&=~(1u<<(i%32)); heldLoad[i]=0; protect(i,false); }
  }
  void remove(int i) {
    select(i,false);
    if (!any()) *this={};
  }
};

struct Phrase {
  char name[ARRANGEMENT_NAME_SIZE];
  uint8_t length;
  uint8_t cycle; // 0 = full, otherwise repeat the first N rows
  bool continueCycle;
  EvolveSettings evolve;
  PhraseRow rows[PHRASE_STEPS];
  int steps() const { return length && length<=PHRASE_STEPS ? length : DEFAULT_STEPS; }
  int sourceStep(int step, CyclePhase incoming) const {
    if (!cycle || cycle>steps() || step<0) return step;
    const int phase=continueCycle && incoming.period==cycle ? incoming.offset : 0;
    return (step+phase)%cycle;
  }
  CyclePhase nextPhase(CyclePhase incoming) const {
    if (!continueCycle || !cycle || cycle>steps()) return {};
    return {cycle, uint8_t(sourceStep(steps(),incoming))};
  }
};

// Chains

struct ChainRow {
  uint16_t phrase;
  uint8_t transpose;
};

struct Chain {
  ChainRow rows[16];
  char name[ARRANGEMENT_NAME_SIZE];
};

// ── Simplified view ("patterns") ────────────────────────────────────────────
// A pattern is a sequence of 1..PROJECT_MAX_PATTERN_LENGTH bars; each bar
// references a phrase plus a hidden transpose. There is deliberately no
// per-bar table override: tables stay controlled by the instrument default
// and phrase fxTBL, as in classic mode.
//
// `length` is the active bar count (1..PROJECT_MAX_PATTERN_LENGTH). Bars
// beyond `length` are not played but stay in the struct for editing undo.
//
// `transpose` is preserved across mode switching (a hidden field, not
// editable in the simplified UI per decision #1).

struct PatternBar {
  uint16_t phrase;          // 0..PROJECT_MAX_PHRASES-1, or EMPTY_VALUE_16
  uint8_t  transpose;        // hidden; preserved from classic chain row
};

struct Pattern {
  uint8_t     length;        // 1..PROJECT_MAX_PATTERN_LENGTH
  PatternBar  bars[PROJECT_MAX_PATTERN_LENGTH];
  char name[ARRANGEMENT_NAME_SIZE];
};

enum class ViewMode : uint8_t {
  classic    = 0,
  simplified = 1,
};

// PlayheadMode controls how the playhead behaves in simplified view:
//   loopActiveBar — playback loops on the bar the cursor is currently
//                   viewing (mimics classic phrase-view playback on the
//                   actively viewed bar). Header shows "Loop: BAR".
//   followPattern — playback runs through the entire pattern from bar 0
//                   to the pattern's last bar, then loops back to bar 0
//                   (like a chain screen playing from its first phrase).
//                   Header shows "Loop: PAT".
//
// Only applies when viewMode == simplified. In classic mode the field is
// ignored (classic chains always advance row by row). Edited from the
// pattern header's "Loop" control and the View window — both write the
// same project field.
enum class PlayheadMode : uint8_t {
  loopActiveBar = 0,
  followPattern = 1,
};

// Project

struct PitchTable {
  char name[PROJECT_PITCH_TABLE_TITLE_LENGTH + 1];
  uint16_t octaveSize;
  uint16_t length;
  uint16_t values[PROJECT_MAX_PITCHES];
  char noteNames[PROJECT_MAX_PITCHES][4];
};

struct MidiCCMapping {
  uint8_t enabled;
  uint8_t channel;
  uint8_t cc;
  uint8_t instrument;
  uint8_t destination;
};

struct Project {
  char title[PROJECT_TITLE_LENGTH + 1];
  char author[PROJECT_TITLE_LENGTH + 1];

  float tickRate;
  ChipType chipType;
  ChipSetup chipSetup;
  int chipsCount;
  uint8_t linearPitch;
  uint8_t signedTrackSpeed;
  uint8_t perceptualEffects;

  // Global 12-TET scale engine. Phrase data always stays chromatic.
  // scaleMode: 0 = Quantizer (playback quantization, SCL FX active), 1 =
  // Note Lock (entry locked to scale notes, SCL FX inert, quantization
  // bypassed).
  uint8_t scaleApply;
  uint8_t scaleMode;
  uint8_t scaleTracksMask;
  uint8_t scaleRoot;
  ScalePreset scalePreset;
  uint16_t scaleCustomMask;

  int tracksCount;
  uint8_t trackVolume[PROJECT_MAX_TRACKS];
  uint8_t trackPan[PROJECT_MAX_TRACKS];
  uint8_t trackReverbSend[PROJECT_MAX_TRACKS];
  uint8_t trackDelaySend[PROJECT_MAX_TRACKS];
  uint8_t trackTilt[PROJECT_MAX_TRACKS];
  InsertConfig trackInserts[PROJECT_MAX_TRACKS][2];
  InsertConfig masterInserts[2];
  GrooveSettings grooveSettings;
  InstrumentEQ masterEQ;
  uint16_t tiltPivotHz;
  uint8_t reverbReturn;
  uint8_t reverbTime;
  uint8_t reverbDamping;
  uint16_t reverbFilterCutoffHz;
  uint16_t reverbHighpassCutoffHz;
  uint8_t reverbAlgorithm; // 0 Clouds, 1 Beads
  uint8_t beadsReverbTime;
  uint8_t beadsReverbTone;
  uint16_t beadsReverbHighpassCutoffHz;
  uint8_t delayReturn;
  uint8_t delayReverbSend;
  uint8_t delayTicks;
  uint8_t delayFeedback;
  uint16_t delayFilterCutoffHz;
  uint8_t delayAlgorithm; // 0 Ping-pong, 1 Tape Echo, 2 Diffusing Echoverb
  uint8_t echoDiffuse;
  uint8_t echoAge;
  uint16_t echoHighpassCutoffHz;
  uint8_t tapeDivision; // 0 1/16, 1 1/8T, 2 1/8, 3 1/8., 4 1/4, 5 1/4., 6 1/2
  uint8_t tapeHeads; // 0 H1, 1 H2, 2 H3, 3 H1+H2, 4 H1+H3, 5 H2+H3, 6 H1+H2+H3
  uint8_t tapeTone;
  uint8_t tapeFlutter;
  uint8_t tapeSpring;
  // Sample save destination preference (Phase 4): 0 = ask every time,
  // 1 = write slice points into the WAV (cue chunks), 2 = keep them in the
  // project only. Set by the save dialog's "don't ask again" checkbox.
  uint8_t sampleSaveChoice;
  MidiCCMapping midiCCMappings[PROJECT_MAX_MIDI_CC_MAPPINGS];

  PitchTable pitchTable;

  // Main project data
  uint16_t song[PROJECT_MAX_LENGTH][PROJECT_MAX_TRACKS];
  uint8_t songHighlight[PROJECT_MAX_LENGTH][PROJECT_MAX_TRACKS];
  char trackNames[PROJECT_MAX_TRACKS][ARRANGEMENT_NAME_SIZE];
  Chain chains[PROJECT_MAX_CHAINS];
  Phrase phrases[PROJECT_MAX_PHRASES];
  Groove grooves[PROJECT_MAX_GROOVES];
  Instrument instruments[PROJECT_MAX_INSTRUMENTS];
  OnsetBank onsets[PROJECT_MAX_INSTRUMENTS];
  Table tables[PROJECT_MAX_TABLES];

  // ── Simplified-view data ────────────────────────────────────────────────
  // viewMode controls how song[row][track] is interpreted:
  //   classic    → cell is a chain index (chains[])
  //   simplified → cell is a pattern index (patterns[])
  // The view mode is chosen when the project is created and is immutable
  // afterwards (conversion between modes is deferred).
  //
  // chainToPatternMap[c] / patternToChainMap[p] record a bidirectional
  // mapping (used by the deferred conversion machinery). EMPTY_VALUE_16 in
  // either map means "no counterpart yet".
  ViewMode viewMode;
  Pattern patterns[PROJECT_MAX_PATTERNS];
  uint16_t chainToPatternMap[PROJECT_MAX_CHAINS];
  uint16_t patternToChainMap[PROJECT_MAX_PATTERNS];
  // Per-project playhead behaviour in simplified view ("Loop: BAR/PAT" in
  // the pattern header; same setting in the View window). Saved in the
  // project file's header. See PlayheadMode above.
  PlayheadMode playheadMode;

  // Additional data for different chips
  uint8_t ayWavetables[256][32]; // 256 wavetables with 32 4-bit values each (AY chip)

  InstrumentEQ eqBanks[PROJECT_EQ_BANKS];
};

extern char projectFileError[41];
extern int projectFileVersion;

// Fill FX names (call this first before loading any projects)
void fillFXNames();
// Initialize an empty project
void projectInit(Project* p);
// Release dynamically allocated instrument data from an initialized project.
void projectFree(Project* p);
// Load project from a file
int projectLoad(Project* p, const char* path);
// Save project to a file
int projectSave(Project* p, const char* path);
// Save instrument to a file
int instrumentSave(Project* p, const char* path, int instrumentIdx);
// Load instrument from a file
int instrumentLoad(Project* p, const char* path, int instrumentIdx);
int instrumentLoadMemory(Project* p, const uint8_t* bytes, size_t size, int instrumentIdx);

// Is chain empty?
int8_t chainIsEmpty(Project* p, int chain);
// Is phrase empty?
int8_t phraseIsEmpty(Project* p, int phrase);
// Is instrument empty?
int8_t instrumentIsEmpty(Project* p, int instrument);
// Is table empty?
int8_t tableIsEmpty(Project* p, int table);
// Is groove empty?
int8_t grooveIsEmpty(Project* p, int groove);
// Is wavetable empty?
int8_t wavetableIsEmpty(Project* p, int wavetable);
// Is pattern empty? (all bars within length have empty phrases)
int8_t patternIsEmpty(Project* p, int pattern);
// Note name in phrase
const char* noteName(Project* p, uint8_t note);
// Get number of tracks for a chip at index
int projectGetChipTracks(Project* p, int chipIndex);
// Get total number of tracks for the project
int projectGetTotalTracks(Project* p);
// Clear a single phrase with proper initialization
void phraseClear(Phrase* phrase);
// Clear a single chain with proper initialization
void chainClear(Chain* chain);
// Clear a single instrument with proper initialization
void instrumentClear(Instrument* instrument);
// Clear a single table with proper initialization
void tableClear(Table* table);
// Clear a single pattern with proper initialization
void patternClear(Pattern* pattern);

#endif // __CHIPNOMAD_LIB__PROJECT_H__
