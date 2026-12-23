#include "doctest.h"
#include "audio_recorder.h"
#include "playback_internal.h"
#include "project_utils.h"
#include "synth/instrument_eq.h"
#include "synth/sample_voice.h"
#include "track_bounce.h"
#include "track_saturation.h"
#include "touch_note.h"
#include "touch_song.h"
#include "touch_arrangement.h"
#include "touch_song_rows.h"
#include "export/export.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

namespace {
constexpr int chopNotes[] = {0, 63, 64, 127};
constexpr int block = 128;
using State = std::unique_ptr<ChipNomadState, decltype(&chipnomadDestroy)>;
constexpr char songFile[] = "build/tests/touch-eight.cct";

void makeSong(Project& p, int rate) {
  projectInitTouchSong(&p);
  REQUIRE(p.tracksCount == 8);
  for (int t = 0; t < 8; ++t) {
    auto& inst = p.instruments[t];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);
    inst.volume = 200;
    auto& s = inst.chip.sample;
    s.pitch = 0;
    s.speedPercent = 100;
    s.start = 0;
    s.end = 255;
    s.attack = s.decay = 0;
    s.sustain = 255;
    s.channels = 1;
    s.sampleRate = rate;
    const int width = rate / 25;
    s.frameCount = t ? rate * 4 : width * 128;
    s.data = static_cast<int16_t*>(std::malloc(s.frameCount * sizeof(int16_t)));
    REQUIRE(s.data);
    for (unsigned i = 0; i < s.frameCount; ++i) {
      // Only the four chosen slices contain sound. Different pitches let
      // us detect stale retriggers in the actual recording.
      int hz = t ? 100 + 50 * t : 0;
      if (!t) for (int j = 0; j < 4; ++j)
        if (int(i) / width == chopNotes[j]) hz = 200 * (j + 1);
      s.data[i] = int16_t(3000 * std::sin(6.28318530718 * hz * i / rate));
    }
    if (!t) sampleSliceInitEven(&s, sliceModeEqual, 128);
    p.trackVolume[t] = 100;
    p.song[0][t] = t;
    p.chains[t].rows[0].phrase = t;
    for (int step = 0; step < (t ? 1 : 16); ++step) {
      auto& row = p.phrases[t].rows[step];
      if (t) row.note = 48;
      else REQUIRE(touch::writeChop(row, chopNotes[step % 4], t, p.pitchTable.length));
      row.volume = 100;
      row.instrument = t;
    }
  }
  selectTouchTrackInsert(&p.trackInserts[1][0], insertSaturation);
  selectTouchTrackInsert(&p.trackInserts[2][0], insertBitcrusher);
}

struct Capture {
  Capture() { trackBounceStart(0); }
  ~Capture() { trackBounceStop(); }
};

void playBar(ChipNomadState* state, int rate, bool edit) {
  auto& p = state->project;
  chipnomadInitChips(state, rate, nullptr);
  Capture capture;
  REQUIRE(chipnomadQueuePlaybackStartSong(state, 0, 0, 1));
  float stereo[block * 2];
  int16_t chunk[block * 2];
  std::vector<int16_t> take;
  int row = -1;
  int transitions[17]{};
  double peak = 0;
  bool gap = false;
  for (int frame = 0; frame < 4 * rate && row < 16; frame += block) {
    REQUIRE(chipnomadRender(state, stereo, block) == block);
    double energy = 0;
    for (float v : stereo) {
      energy += v * v;
      peak = std::max(peak, std::abs(double(v)));
    }
    REQUIRE(std::isfinite(energy));
    if (frame > block && energy == 0) gap = true;
    int count = trackBouncePop(chunk, block);
    take.insert(take.end(), chunk, chunk + 2 * count);
    auto* status = chipnomadGetPlaybackStatus(state);
    int current = status->tracks[0].phraseRow;
    if (current == row) continue;
    ++row;
    CAPTURE(row);
    REQUIRE(current == row % 16);
    transitions[row] = frame;
    for (int t = 1; t < 8; ++t) {
      CAPTURE(t);
      REQUIRE(status->tracks[t].phraseRow == current);
      auto* voice = state->sampleVoices[t][0];
      REQUIRE(voice->active());
      if (row < 16) CHECK(voice->playbackFrame() >= frame - block);
    }
    if (!edit) continue;
    if (row == 2) CHECK(state->playbackState.tracks[1].note.fx[fxDSN].fxValue == 110);
    if (row == 3) CHECK(chipnomadReadSpectrum(state) != nullptr);
    if (row == 5) {
      CHECK(state->audioProject.trackInserts[1][0].values[0] == 244);
      CHECK(state->audioProject.trackInserts[2][0].values[1] == 7);
    }
    if (row == 7) CHECK(state->audioProject.instruments[3].volume == 154);
    if (row == 1) {
      REQUIRE(chipnomadQueueLiveFX(state, 1, 0, 0, 0, {fxDSN, 110}));
    } else if (row == 2) {
      EQPreview eq{};
      eq.scope = EQPreview::master;
      instrumentEQDefaults(&eq.eq);
      eq.eq.bands[1].gain = 8;
      chipnomadQueueEQPreview(state, eq);
    } else if (row == 4) {
      chipnomadQueueEQPreview(state, {});
      insertEdit(&p.trackInserts[1][0], 0, 244);
      insertEdit(&p.trackInserts[2][0], 1, 7);
      REQUIRE(chipnomadQueueProjectRefresh(state));
    } else if (row == 6) {
      p.instruments[3].volume = 154;
      REQUIRE(chipnomadQueueProjectRefresh(state));
    } else if (row == 8) {
      p.tickRate = 40; // 100 BPM
      REQUIRE(chipnomadQueueProjectRefresh(state));
    }
  }
  REQUIRE(row == 16);
  CHECK_FALSE(gap);
  CHECK(peak > .01);
  CHECK(peak < 1);
  CHECK(trackBounceDropped() == 0);
  REQUIRE(int(take.size()) == 2 * (transitions[16] + block));
  const char* path = "build/tests/touch-eight-track.wav";
  RecordingWavWriter writer;
  REQUIRE(writer.open(path, rate, 2, 16) == 0);
  REQUIRE(writer.write(take.data(), take.size() / 2) == 0);
  REQUIRE(writer.close() == 0);
  InstrumentSample wav{};
  char error[128]{};
  REQUIRE(sampleLoadWav16(path, &wav, error, sizeof(error)) == 0);
  std::unique_ptr<int16_t, decltype(&std::free)> pcm(wav.data, std::free);
  std::remove(path);
  REQUIRE(wav.channels == 2);
  REQUIRE(wav.sampleRate == unsigned(rate));
  REQUIRE(wav.frameCount == take.size() / 2);
  REQUIRE(std::equal(take.begin(), take.end(), pcm.get()));
  for (int i = 0; i < 16; ++i) {
    CAPTURE(i);
    const int length = transitions[i+1] - transitions[i];
    if (i != 8) CHECK(std::abs(length - 6 * rate / (edit && i < 8 ? 32 : 40)) <= block);
    int rises = 0;
    for (int j = rate / 100; j < 3 * rate / 100; ++j) {
      int pos = 2 * (transitions[i] + j);
      if (take[pos-2] <= 0 && take[pos] > 0) ++rises;
    }
    CHECK(std::abs(rises - 4 * (i % 4 + 1)) <= 1);
  }
}
} // namespace

TEST_CASE("Touch eight tracks keep adjacent chops in time during edits and after reload") {
  for (int rate : {44100, 48000}) {
    CAPTURE(rate);
    State state(chipnomadCreate(), chipnomadDestroy);
    makeSong(state->project, rate);
    playBar(state.get(), rate, true);
    REQUIRE(projectSave(&state->project, songFile) == 0);
    state.reset(chipnomadCreate());
    auto& p = state->project;
    projectInitTouchSong(&p);
    REQUIRE(projectLoad(&p, songFile) == 0);
    std::remove(songFile);
    CHECK(p.tickRate == 40);
    CHECK(p.instruments[3].volume == 154);
    CHECK(adaptiveSaturation(p.trackInserts[1][0]));
    CHECK(p.trackInserts[1][0].values[0] == 244);
    CHECK(p.trackInserts[2][0].values[1] == 7);
    REQUIRE(sampleSliceBoundCount(&p.instruments[0].chip.sample) == 128);
    playBar(state.get(), rate, false);
  }
}

TEST_CASE("Touch sample pitch, speed, region and random slice affect the playing voice") {
  constexpr int rate = 48000;
  State state(chipnomadCreate(), chipnomadDestroy);
  auto& p = state->project;
  makeSong(p, rate);
  // One independent command on each track, with the same playback clock.
  const FXCell commands[] = {{fxRNS, 0}, {fxSPT, 12}, {fxSPT, 244}, {fxSSP, 102},
                             {fxSST, 64}, {fxSTA, 64}, {fxSEN, 4}, {fxSSP, 51}};
  for (int t = 0; t < 8; ++t) p.phrases[t].rows[0].fx[0] = commands[t];
  chipnomadInitChips(state.get(), rate, nullptr);
  REQUIRE(chipnomadQueuePlaybackStartSong(state.get(), 0, 0, 1));
  float stereo[block * 2];
  auto render = [&](int blocks) {
    for (int i = 0; i < blocks; ++i)
      REQUIRE(chipnomadRender(state.get(), stereo, block) == block);
  };
  auto cursor = [&](int t) { return state->sampleVoices[t][0]->playbackFrame(); };
  render(1);
  auto& track = state->playbackState.tracks[0];
  REQUIRE(track.rnsSeeded);
  const int slice = track.rnsSlice;
  REQUIRE(slice < 128);
  const int start = p.instruments[0].chip.sample.sliceBounds[slice];
  CHECK(cursor(0) == doctest::Approx(start + block).epsilon(.00001));
  render(9);
  CHECK(track.rnsSlice == slice);
  CHECK(cursor(0) == doctest::Approx(start + 10 * block).epsilon(.00001));
  CHECK(cursor(7) == doctest::Approx(10 * block));
  CHECK(cursor(1) == doctest::Approx(cursor(7) * 2).epsilon(.001));
  CHECK(cursor(2) == doctest::Approx(cursor(7) / 2).epsilon(.001));
  // Granular speed advances by hops. Compare displacement over two
  // complete 40 ms windows rather than the absolute grain cursor.
  const double speedStart = cursor(3);
  const double plainStart = cursor(7);
  CHECK(cursor(4) == cursor(5));
  CHECK(cursor(4) == doctest::Approx(sampleMarkerToStartFrame(4 * rate, 64) + cursor(7)));
  REQUIRE(state->sampleVoices[6][0]->active());
  render(30);
  CHECK(cursor(3) - speedStart == doctest::Approx(2 * (cursor(7) - plainStart)));
  CHECK(std::abs(cursor(6) - sampleMarkerToEndFrame(4 * rate, 4)) <= 1);
  CHECK(state->sampleVoices[7][0]->active());
}

TEST_CASE("7g WAV stems use the chosen Song row on every track and declare their actual length") {
  constexpr int rate = 44100;
  State state(chipnomadCreate(), chipnomadDestroy);
  auto& p = state->project;
  makeSong(p, rate);
  // Intro on row 0. Start export on the single bar that follows it.
  for (int t = 0; t < p.tracksCount; ++t) p.song[1][t] = t;
  ExporterWAV stems("build/tests/touch-seven", &p, 1, rate, 16, 1.0f, true);
  int seconds = 0;
  while (stems.next() != -1) REQUIRE(++seconds <= 64);
  REQUIRE(stems.finish() == 0);
  for (int t = 0; t < p.tracksCount; ++t) {
    CAPTURE(t);
    char path[128];
    std::snprintf(path, sizeof(path), "build/tests/touch-seven-%02d.wav", t + 1);
    FILE* f = std::fopen(path, "rb");
    REQUIRE(f);
    unsigned char header[44];
    REQUIRE(std::fread(header, 1, sizeof(header), f) == sizeof(header));
    // The first track has a 40 ms chop and then silence, the others
    // sustain different tones. Check the actual isolation, not just sizes.
    std::vector<int16_t> audio(rate / 5 * 2);
    REQUIRE(std::fread(audio.data(), sizeof(int16_t), audio.size(), f) == audio.size());
    int rises = 0, gapPeak = 0;
    for (int j = rate / 100; j < 3 * rate / 100; ++j)
      if (audio[2*j-2] <= 0 && audio[2*j] > 0) ++rises;
    CHECK(std::abs(rises - (t ? 2 + t : 4)) <= 1);
    for (int j = rate / 10; j < rate / 8; ++j)
      gapPeak = std::max(gapPeak, std::abs(int(audio[2*j])));
    if (!t) CHECK(gapPeak < 5);
    else CHECK(gapPeak > 50);
    std::fseek(f, 0, SEEK_END);
    long bytes = std::ftell(f);
    std::fclose(f);
    std::remove(path);
    auto size = [&](int pos) {
      return header[pos] + 256L * header[pos+1] + 65536L * header[pos+2] + 16777216L * header[pos+3];
    };
    CHECK(size(4) == bytes - 8);
    CHECK(size(40) == bytes - 44);
    CHECK(std::abs((bytes - 44) / 4 - 3 * rate) < rate / 100);
  }
}

TEST_CASE("7g a stem collision preserves the previous take and removes only new output") {
  State state(chipnomadCreate(), chipnomadDestroy);
  projectInitTouchSong(&state->project);
  const char* existing = "build/tests/keep-take-02.wav";
  FILE* f = std::fopen(existing, "wb");
  REQUIRE(f);
  std::fputs("earlier", f);
  std::fclose(f);
  ExporterWAV stems("build/tests/keep-take", &state->project, 0, 48000, 24, 1.0f, true);
  CHECK(stems.next() == -1);
  CHECK(stems.finish() != 0);
  f = std::fopen("build/tests/keep-take-01.wav", "rb");
  CHECK_FALSE(f);
  if (f) std::fclose(f);
  f = std::fopen(existing, "rb");
  REQUIRE(f);
  char bytes[8]{};
  CHECK(std::fread(bytes, 1, sizeof(bytes), f) == 7);
  CHECK(std::strcmp(bytes, "earlier") == 0);
  std::fclose(f);
  std::remove(existing);
}

TEST_CASE("7g four bars repeated with a unique last bar export the right chops after reopening") {
  constexpr int rate = 48000;
  State state(chipnomadCreate(), chipnomadDestroy);
  auto& p = state->project;
  makeSong(p, rate);
  // Isolate the chopped instrument to measure pitch in the exported mix.
  for (int t = 1; t < p.tracksCount; ++t) p.song[0][t] = EMPTY_VALUE_16;
  for (int i = 1; i < 4; ++i) p.chains[0].rows[i].phrase = 0;
  touch::SongRowCopy copy;
  REQUIRE(touch::editSongRow(p, 0, touch::RowAction::repeat, copy) == touch::RowResult::changed);
  REQUIRE(touch::makeUnique(p, 1, 0, 3) == touch::UniqueResult::changed);
  int variation = touch::barValue(p, p.song[1][0], 3);
  REQUIRE(variation != 0);
  REQUIRE(touch::writeChop(p.phrases[variation].rows[0], 127, 0, p.pitchTable.length));
  REQUIRE(projectSave(&p, songFile) == 0);
  state.reset(chipnomadCreate());
  projectInitTouchSong(&state->project);
  REQUIRE(projectLoad(&state->project, songFile) == 0);
  std::remove(songFile);
  const char* path = "build/tests/touch-arrangement.wav";
  ExporterWAV mix(path, &state->project, 0, rate, 16, 1.0f);
  int seconds = 0;
  while (mix.next() != -1) REQUIRE(++seconds <= 25);
  REQUIRE(mix.finish() == 0);
  InstrumentSample wav{};
  char error[128]{};
  REQUIRE(sampleLoadWav16(path, &wav, error, sizeof(error)) == 0);
  std::unique_ptr<int16_t, decltype(&std::free)> pcm(wav.data, std::free);
  std::remove(path);
  REQUIRE(wav.channels == 2);
  REQUIRE(wav.sampleRate == rate);
  REQUIRE(std::abs(int(wav.frameCount) - 24 * rate) < rate / 100);
  for (int step = 0; step < 128; ++step) {
    CAPTURE(step);
    int rises = 0, peak = 0;
    for (int j = rate / 100; j < 3 * rate / 100; ++j) {
      int pos = 2 * (step * (3 * rate / 16) + j);
      peak = std::max(peak, std::abs(int(pcm.get()[pos])));
      if (pcm.get()[pos-2] <= 0 && pcm.get()[pos] > 0) ++rises;
    }
    CHECK(peak > 0);
    CHECK(peak < 32767);
    CHECK(std::abs(rises - (step == 112 ? 16 : 4 * (step % 4 + 1))) <= 1);
  }
}

TEST_CASE("7g WAV export preserves 24 and 32 bit sizes and cancels partial files") {
  State state(chipnomadCreate(), chipnomadDestroy);
  constexpr int rate = 44100;
  makeSong(state->project, rate);
  const char* path = "build/tests/touch-depth.wav";
  for (int bits : {24, 32}) {
    CAPTURE(bits);
    {
      ExporterWAV partial(path, &state->project, 0, rate, bits, 1.0f);
      REQUIRE(partial.next() == 1);
      partial.cancel();
    }
    ExporterWAV mix(path, &state->project, 0, rate, bits, 1.0f);
    REQUIRE(mix.next() == 1);
    REQUIRE(mix.finish() == 0);
    FILE* f = std::fopen(path, "rb");
    REQUIRE(f);
    unsigned char header[44];
    REQUIRE(std::fread(header, 1, sizeof(header), f) == sizeof(header));
    CHECK(header[20] == (bits == 32 ? 3 : 1));
    CHECK(header[34] == bits);
    std::fseek(f, 0, SEEK_END);
    CHECK(std::ftell(f) == 44 + rate * 2 * (bits / 8));
    std::fclose(f);
    std::remove(path);
  }
}

TEST_CASE("7h Rest keeps a four-bar intro in Song, WAV and Stems after CCT reload") {
  constexpr int rate = 44100;
  State state(chipnomadCreate(), chipnomadDestroy);
  auto& p = state->project;
  makeSong(p, rate);
  // Silent timing reference on T1. The first audible signal must be T2.
  for (int t = 1; t < p.tracksCount; ++t) p.song[0][t] = EMPTY_VALUE_16;
  phraseClear(&p.phrases[0]);
  for (int i = 0; i < 4; ++i) p.chains[0].rows[i].phrase = 0;
  p.song[1][1] = 1;
  touch::Arrangement picker;
  REQUIRE(picker.open(p, false, 0, 1, 0));
  REQUIRE(picker.suggestedRest == 4);
  REQUIRE(picker.placeRest(p, picker.suggestedRest));
  REQUIRE(projectSave(&p, songFile) == 0);
  state.reset(chipnomadCreate());
  auto& q = state->project;
  projectInitTouchSong(&q);
  REQUIRE(projectLoad(&q, songFile) == 0);
  std::remove(songFile);
  REQUIRE(touch::Arrangement::restLength(q, q.song[0][1]) == 4);
  REQUIRE(q.song[1][1] == 1);

  auto onset = [&](int start, bool stems) {
    const char* path = "build/tests/rest-mix.wav";
    ExporterWAV out(stems ? "build/tests/rest-stem" : path, &q, start, rate, 16, 1.0f, stems);
    int seconds = 0;
    while (out.next() != -1) REQUIRE(++seconds <= 160);
    REQUIRE(out.finish() == 0);
    InstrumentSample wav{};
    char error[128]{};
    REQUIRE(sampleLoadWav16(stems ? "build/tests/rest-stem-02.wav" : path,
                            &wav, error, sizeof(error)) == 0);
    std::unique_ptr<int16_t, decltype(&std::free)> pcm(wav.data, std::free);
    if (stems) {
      for (int i = 1; i <= q.tracksCount; ++i) {
        char file[80];
        std::snprintf(file, sizeof(file), "build/tests/rest-stem-%02d.wav", i);
        std::remove(file);
      }
    } else std::remove(path);
    REQUIRE(wav.sampleRate == rate);
    REQUIRE(wav.channels == 2);
    for (unsigned i = 0; i < wav.frameCount; ++i)
      if (std::abs(int(pcm.get()[2*i])) > 40) return int(i);
    return -1;
  };
  const int attack = onset(1, false);
  REQUIRE(attack >= 0);
  REQUIRE(attack < block);
  const int expected = 12 * rate + attack;
  CHECK(onset(0, false) == expected);
  CHECK(onset(0, true) == expected);
  chipnomadInitChips(state.get(), rate, nullptr);
  REQUIRE(chipnomadQueuePlaybackStartSong(state.get(), 0, 0, 1));
  float stereo[block * 2];
  int heard = -1;
  for (int frame = 0; frame < 13 * rate && heard < 0; frame += block) {
    REQUIRE(chipnomadRender(state.get(), stereo, block) == block);
    for (int i = 0; i < block; ++i) {
      if (std::abs(stereo[2*i]) > .00125f) { heard = frame + i; break; }
    }
  }
  CHECK(std::abs(heard - expected) <= 1);
}
