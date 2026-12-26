#include <initializer_list>
#include "doctest.h"

#include "project.h"
#include "project_instruments.h"
#include "synth/sample_voice.h"

#include <cstddef>
#include <cstdio>
#include <cstring>

namespace {
void prepareSampleProject(Project& saved) {
  projectInit(&saved);
  saved.chipsCount = 1;
  saved.tracksCount = 1;
  saved.chipType = ChipType::AY;
  std::strcpy(saved.pitchTable.name, "Test");
  saved.pitchTable.length = 1;
  saved.pitchTable.octaveSize = 12;
  std::strcpy(saved.pitchTable.noteNames[0], "C-4");
  saved.pitchTable.values[0] = 1000;
  getInstrumentFunctions(InstrumentType::Sample).init(&saved.instruments[0]);
}
}

TEST_SUITE("slice_sentinel") {


// Sentinel encoding: 0 off, 1..64 EQUAL, 65..128 AUTO, 129..192 LAZY.
TEST_CASE("Slice sentinel encoding, defaults and layout") {
  SUBCASE("sampleEncodeSlice and decode round-trip every mode") {
    const uint8_t counts[] = {1, 2, 32, 64};
    for (uint8_t count : counts) {
      const uint8_t equal = sampleEncodeSlice(sliceModeEqual, count);
      CHECK(equal == count);
      CHECK(sampleDecodeSliceMode(equal) == sliceModeEqual);
      CHECK(sampleDecodeSliceCount(equal) == count);

      const uint8_t autoSlice = sampleEncodeSlice(sliceModeAuto, count);
      CHECK(autoSlice == (uint8_t)(64 + count));
      CHECK(sampleDecodeSliceMode(autoSlice) == sliceModeAuto);
      CHECK(sampleDecodeSliceCount(autoSlice) == count);

      const uint8_t lazy = sampleEncodeSlice(sliceModeLazy, count);
      CHECK(lazy == (uint8_t)(128 + count));
      CHECK(sampleDecodeSliceMode(lazy) == sliceModeLazy);
      CHECK(sampleDecodeSliceCount(lazy) == count);
    }
  }

  SUBCASE("sampleEncodeSlice clamps counts and off always yields 0") {
    CHECK(sampleEncodeSlice(sliceModeOff, 8) == 0);
    CHECK(sampleEncodeSlice(sliceModeOff, 0) == 0);
    CHECK(sampleEncodeSlice(sliceModeEqual, 0) == 1);
    CHECK(sampleEncodeSlice(sliceModeAuto, 0) == 65);
    CHECK(sampleEncodeSlice(sliceModeLazy, 0) == 129);
    CHECK(sampleEncodeSlice(sliceModeEqual, 200) == 254);
    CHECK(sampleEncodeSlice(sliceModeAuto, 200) == 383);
    CHECK(sampleEncodeSlice(sliceModeLazy, 200) == 447);
  }

  SUBCASE("sampleDecodeSliceMode rejects reserved and zero values") {
    CHECK(sampleDecodeSliceMode(0) == sliceModeOff);
    CHECK(sampleDecodeSliceMode(193) == sliceModeOff);
    CHECK(sampleDecodeSliceMode(255) == sliceModeOff);
    CHECK(sampleDecodeSliceCount(193) == 0);
    CHECK(sampleDecodeSliceCount(255) == 0);
  }

  SUBCASE("sampleNormalizeSliceEx keeps sentinels and zeroes garbage") {
    CHECK(sampleNormalizeSliceEx(0) == 0);
    CHECK(sampleNormalizeSliceEx(1) == 1);
    CHECK(sampleNormalizeSliceEx(8) == 8);
    CHECK(sampleNormalizeSliceEx(65) == 65);
    CHECK(sampleNormalizeSliceEx(192) == 192);
    CHECK(sampleNormalizeSliceEx(193) == 0);
    CHECK(sampleNormalizeSliceEx(255) == 0);
  }

  SUBCASE("sampleActsAsSliced truth table") {
    InstrumentSample sample;
    std::memset(&sample, 0, sizeof(sample));

    sample.slice = 0;
    CHECK(sampleActsAsSliced(&sample) == 0);
    sample.slice = 8;
    CHECK(sampleActsAsSliced(&sample) == 1);
    sample.slice = sampleEncodeSlice(sliceModeAuto, 8);
    CHECK(sampleActsAsSliced(&sample) == 1);
    sample.slice = sampleEncodeSlice(sliceModeLazy, 8);
    CHECK(sampleActsAsSliced(&sample) == 1);
    CHECK(sampleActsAsSliced(NULL) == 0);
  }

  SUBCASE("legacy slice values load as EQUAL with no bounds") {
    CHECK(sampleDecodeSliceMode(2) == sliceModeEqual);
    CHECK(sampleDecodeSliceMode(4) == sliceModeEqual);
    CHECK(sampleDecodeSliceMode(8) == sliceModeEqual);
    CHECK(sampleDecodeSliceMode(16) == sliceModeEqual);
    CHECK(sampleDecodeSliceMode(32) == sliceModeEqual);
    CHECK(sampleDecodeSliceCount(8) == 8);
  }

  SUBCASE("sample instrument init defaults sensitivity and clears bounds") {
    Project p;
    projectInit(&p);
    getInstrumentFunctions(InstrumentType::Sample).init(&p.instruments[0]);
    const InstrumentSample* sample = &p.instruments[0].chip.sample;
    CHECK(sample->autoSensitivity == 50);
    CHECK(sample->trimFirst == 0);
    CHECK(sample->trimLast == 0);
    CHECK(sample->slice == 0);
    for (int i = 0; i < PROJECT_SAMPLE_MAX_SLICES; ++i) CHECK(sample->sliceBounds[i] == 0);
  }

  SUBCASE("InstrumentSample slicing fields add about 516 bytes") {
    // autoSensitivity (1 byte) + alignment padding + sliceBounds (4 * 128).
    // Keep the original slice budget independent of the two trim positions.
    constexpr auto sliceBytes = offsetof(InstrumentSample, trimFirst) -
                                offsetof(InstrumentSample, autoSensitivity);
    CHECK(sizeof(InstrumentSample::sliceBounds) == 128 * sizeof(uint32_t));
    CHECK(sliceBytes >= 513);
    CHECK(sliceBytes <= 516);
    CHECK(offsetof(InstrumentSample, trimLast) == offsetof(InstrumentSample, trimFirst) + sizeof(uint32_t));
    // Source metadata follows trim without changing the slicing fields.
    CHECK(offsetof(InstrumentSample, music) == offsetof(InstrumentSample, trimLast) + sizeof(uint32_t));
    CHECK(sizeof(SampleMusic) == 4 * sizeof(uint32_t));
    // Keep the original trim and padding budget, excluding only those four words.
    CHECK(sizeof(InstrumentSample) - sizeof(SampleMusic) - offsetof(InstrumentSample, autoSensitivity)
          <= 520 + 2 * sizeof(uint32_t));
  }
}

TEST_CASE("Slice sentinel project save and load") {
  SUBCASE("sample sentinel, sensitivity and bounds survive save and load") {
    Project saved, loaded;
    projectInit(&loaded);
    prepareSampleProject(saved);
    std::strcpy(saved.instruments[0].name, "Sliced");
    InstrumentSample* sample = &saved.instruments[0].chip.sample;
    sample->slice = sampleEncodeSlice(sliceModeAuto, 3);
    sample->autoSensitivity = 77;
    sample->sliceBounds[0] = 0;
    sample->sliceBounds[1] = 1234;
    sample->sliceBounds[2] = 5678;

    const char* path = "build/tests/slice_sentinel_io.cct";
    REQUIRE(projectSave(&saved, path) == 0);
    INFO(projectFileError);
    REQUIRE(projectLoad(&loaded, path) == 0);

    CHECK(loaded.instruments[0].type == InstrumentType::Sample);
    const InstrumentSample* loadedSample = &loaded.instruments[0].chip.sample;
    CHECK(loadedSample->slice == sampleEncodeSlice(sliceModeAuto, 3));
    CHECK(sampleDecodeSliceMode(loadedSample->slice) == sliceModeAuto);
    CHECK(sampleDecodeSliceCount(loadedSample->slice) == 3);
    CHECK(loadedSample->autoSensitivity == 77);
    CHECK(loadedSample->sliceBounds[0] == 0);
    CHECK(loadedSample->sliceBounds[1] == 1234);
    CHECK(loadedSample->sliceBounds[2] == 5678);
    CHECK(loadedSample->sliceBounds[3] == 0);
  }

  SUBCASE("legacy slice: 8 file loads as EQUAL 8 with empty bounds") {
    Project saved, loaded;
    projectInit(&loaded);
    prepareSampleProject(saved);
    InstrumentSample* sample = &saved.instruments[0].chip.sample;
    sample->slice = 8;

    const char* path = "build/tests/slice_legacy_io.cct";
    REQUIRE(projectSave(&saved, path) == 0);
    INFO(projectFileError);
    REQUIRE(projectLoad(&loaded, path) == 0);

    const InstrumentSample* loadedSample = &loaded.instruments[0].chip.sample;
    CHECK(loadedSample->slice == 8);
    CHECK(sampleDecodeSliceMode(loadedSample->slice) == sliceModeEqual);
    CHECK(sampleDecodeSliceCount(loadedSample->slice) == 8);
    CHECK(loadedSample->autoSensitivity == 50);
    for (int i = 0; i < PROJECT_SAMPLE_MAX_SLICES; ++i) CHECK(loadedSample->sliceBounds[i] == 0);
  }

  SUBCASE("reserved sentinel byte loads as off") {
    Project saved, loaded;
    projectInit(&loaded);
    prepareSampleProject(saved);
    saved.instruments[0].chip.sample.slice = 200;

    const char* path = "build/tests/slice_reserved_io.cct";
    REQUIRE(projectSave(&saved, path) == 0);
    INFO(projectFileError);
    REQUIRE(projectLoad(&loaded, path) == 0);
    CHECK(loaded.instruments[0].chip.sample.slice == 0);
  }
}

} // TEST_SUITE

TEST_CASE("Touch chop 128 survives project IO without aliasing Auto 64") {
  Project saved,loaded;
  projectInit(&loaded);
  prepareSampleProject(saved);
  auto& s=saved.instruments[0].chip.sample;
  sampleSliceInitEven(&s,sliceModeEqual,128);
  const char* path="build/tests/eq128.cct";
  REQUIRE(projectSave(&saved,path)==0);
  REQUIRE(projectLoad(&loaded,path)==0);
  CHECK(sampleDecodeSliceCount(loaded.instruments[0].chip.sample.slice)==128);
  CHECK(sampleDecodeSliceCount(128)==64);
  CHECK(sampleDecodeSliceMode(128)==sliceModeAuto);
  std::remove(path);
}

#include "touch_note.h"
TEST_CASE("Touch chop extended boundaries and note selection survive reload") {
  Project saved,loaded;
  projectInit(&loaded);
  prepareSampleProject(saved);
  auto& s=saved.instruments[0].chip.sample;
  const char* path="build/tests/extended128.cct";
  for (auto mode:{sliceModeAuto,sliceModeLazy,sliceModeEqual}) {
    for (int count=1;count<=128;count++) {
      auto code=sampleEncodeSlice(mode,count);
      CHECK(sampleDecodeSliceCount(code)==count);
      CHECK(sampleDecodeSliceMode(code)==mode);
    }
    s.slice=sampleEncodeSlice(mode,128);
    for (int i=0;i<128;i++) s.sliceBounds[i]=1000000u*i;
    auto& row=saved.phrases[0].rows[0];
    REQUIRE(touch::writeChop(row,127,0,96));
    REQUIRE(projectSave(&saved,path)==0);
    REQUIRE(projectLoad(&loaded,path)==0);
    auto& restored=loaded.instruments[0].chip.sample;
    CHECK(restored.slice==s.slice);
    CHECK(restored.sliceBounds[127]==127000000);
    CHECK(touch::chosenChop(loaded.phrases[0].rows[0],128)==127);
  }
  std::remove(path);
}

TEST_CASE("Touch chop selects each part with short pitch tables and respects occupied FX") {
  Phrase ph; phraseClear(&ph); auto& r=ph.rows[0];
  for (int n:{4,8,16,32,64,128}) for (int i=n-1;i>=0;i--) {
    REQUIRE(touch::writeChop(r,i,1,72));
    CHECK(touch::chosenChop(r,n)==i);
    CHECK(r.instrument==1);
    CHECK(r.note<72);
  }
  for (auto& fx:r.fx) fx={fxPAN,80};
  CHECK_FALSE(touch::writeChop(r,127,1,72));
  CHECK(r.fx[0].value==80);
}
