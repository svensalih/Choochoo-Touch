#include "doctest.h"
#include "project.h"
#include "project_audio_guard.h"
#include "touch_backup.h"
#include "project_utils.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>

namespace {
using OwnedProject = std::unique_ptr<Project, void(*)(Project*)>;
OwnedProject newProject() {
  OwnedProject p(new Project, [](Project* p) { projectFree(p); delete p; });
  projectInitAY(p.get());
  return p;
}
std::string readFile(const char* path) {
  std::ifstream file(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}
void fillSample(InstrumentSample& sample, int channels, int seed) {
  std::strcpy(sample.path, "missing-original-archive-test.wav");
  sample.sampleRate = 32000;
  sample.frameCount = 64;
  sample.channels = channels;
  sample.data = static_cast<int16_t*>(std::malloc(64 * channels * sizeof(int16_t)));
  REQUIRE(sample.data != nullptr);
  for (int n = 0; n < 64 * channels; ++n) sample.data[n] = (n % 2 ? -1 : 1) * (seed + n);
}
void checkSample(const InstrumentSample& expected, const InstrumentSample& actual) {
  REQUIRE(actual.data != nullptr);
  CHECK(actual.frameCount == expected.frameCount);
  CHECK(actual.channels == expected.channels);
  CHECK(actual.sampleRate == expected.sampleRate);
  CHECK(std::strcmp(actual.path, expected.path) == 0);
  REQUIRE(actual.frameCount == expected.frameCount);
  REQUIRE(actual.channels == expected.channels);
  CHECK(std::memcmp(actual.data, expected.data, expected.frameCount * expected.channels * sizeof(int16_t)) == 0);
}
}

TEST_CASE("upstream song archives retain native patches and every sample oscillator") {
  fillFXNames();
  auto saved = newProject(), loaded = newProject(), legacy = newProject();
  const InstrumentType types[] = {InstrumentType::OPLL, InstrumentType::VRC7,
    InstrumentType::OPL2, InstrumentType::OPL3, InstrumentType::SegaPSG,
    InstrumentType::GBPulse, InstrumentType::GBNoise, InstrumentType::DX7,
    InstrumentType::GenesisFM, InstrumentType::ArcadeFM};
  for (int n = 0; n < 10; ++n) getInstrumentFunctions(types[n]).init(&saved->instruments[n + 8]);
  saved->instruments[15].chip.dx7.voice[20] = 12;
  saved->instruments[15].chip.dx7.bankId = 900;
  saved->instruments[15].chip.dx7.fineTune = -37;
  REQUIRE(projectSave(saved.get(), "build/tests/archive-legacy.cct") == 0);
  CHECK(readFile("build/tests/archive-legacy.cct").find("# ChooChooTracker Module 13.0") == 0);
  REQUIRE(projectLoad(legacy.get(), "build/tests/archive-legacy.cct") == 0);

  getInstrumentFunctions(InstrumentType::Sample).init(&saved->instruments[0]);
  fillSample(saved->instruments[0].chip.sample, 2, 1000);
  saved->instruments[0].chip.sample.slice = 4;
  saved->instruments[0].chip.sample.speedPercent = 125;
  getInstrumentFunctions(InstrumentType::SCWF).init(&saved->instruments[2]);
  for (int n = 0; n < 2; ++n) fillSample(saved->instruments[2].chip.scwf.oscillator[n], 1, 2000 + n * 100);
  getInstrumentFunctions(InstrumentType::BYOWTBL).init(&saved->instruments[4]);
  for (int n = 0; n < 2; ++n) {
    auto& wavetable = saved->instruments[4].chip.byowtbl;
    fillSample(wavetable.oscillator[n], 1, 3000 + n * 100);
    wavetable.frameSize[n] = 32; wavetable.tableFrames[n] = 2; wavetable.frameIndex[n] = 1;
  }
  // An empty sample slot must not shift the archive's later sample indices.
  getInstrumentFunctions(InstrumentType::Sample).init(&saved->instruments[1]);
  REQUIRE(projectSave(saved.get(), "build/tests/archive-mixed.cct") == 0);
  CHECK(readFile("build/tests/archive-mixed.cct").substr(0, 2) == "PK");
  REQUIRE(projectLoad(loaded.get(), "build/tests/archive-mixed.cct") == 0);
  checkSample(saved->instruments[0].chip.sample, loaded->instruments[0].chip.sample);
  CHECK(loaded->instruments[0].chip.sample.slice == 4);
  CHECK(loaded->instruments[0].chip.sample.speedPercent == 125);
  CHECK(loaded->instruments[1].chip.sample.data == nullptr);
  for (int n = 0; n < 2; ++n) {
    checkSample(saved->instruments[2].chip.scwf.oscillator[n], loaded->instruments[2].chip.scwf.oscillator[n]);
    checkSample(saved->instruments[4].chip.byowtbl.oscillator[n], loaded->instruments[4].chip.byowtbl.oscillator[n]);
    CHECK(loaded->instruments[4].chip.byowtbl.frameSize[n] == 32);
    CHECK(loaded->instruments[4].chip.byowtbl.tableFrames[n] == 2);
    CHECK(loaded->instruments[4].chip.byowtbl.frameIndex[n] == 1);
  }
  for (int n = 8; n < 18; ++n) {
    CAPTURE(n);
    REQUIRE(instrumentSave(saved.get(), "build/tests/archive-before.cni", n) == 0);
    REQUIRE(instrumentSave(loaded.get(), "build/tests/archive-after.cni", n) == 0);
    REQUIRE(instrumentSave(legacy.get(), "build/tests/archive-legacy.cni", n) == 0);
    CHECK(readFile("build/tests/archive-before.cni") == readFile("build/tests/archive-after.cni"));
    CHECK(readFile("build/tests/archive-before.cni") == readFile("build/tests/archive-legacy.cni"));
  }
  REQUIRE(projectSave(loaded.get(), "build/tests/archive-resaved.cct") == 0);
  CHECK(readFile("build/tests/archive-mixed.cct") == readFile("build/tests/archive-resaved.cct"));
  for (const char* name : {"archive-legacy.cct", "archive-mixed.cct", "archive-resaved.cct",
                          "archive-before.cni", "archive-after.cni", "archive-legacy.cni"})
    std::remove((std::string("build/tests/") + name).c_str());
}

TEST_CASE("AMBR 7e distinguishes missing audio from blank instruments and loaded PCM") {
  auto p=newProject();
  for (auto type:{InstrumentType::Sample,InstrumentType::SCWF,InstrumentType::BYOWTBL}) {
    auto& inst=p->instruments[7];
    getInstrumentFunctions(type).init(&inst);
    CHECK(missingProjectAudio(*p)==-1);
    auto& sample=type==InstrumentType::Sample ? inst.chip.sample :
      type==InstrumentType::SCWF ? inst.chip.scwf.oscillator[1] : inst.chip.byowtbl.oscillator[1];
    std::strcpy(sample.path,"missing-7e.wav");
    CHECK(missingProjectAudio(*p)==7);
    sample.path[0]=0;
    sample.frameCount=64;
    CHECK(missingProjectAudio(*p)==7);
    sample.frameCount=0;
  }
}

TEST_CASE("AMBR 7e Save As, backup and moved archive retain embedded audio") {
  fillFXNames();
  auto p=newProject(), opened=newProject(), damaged=newProject(), restored=newProject();
  const std::string song="build/tests/7e-source.cct", backup=song+".bak.cct";
  const char* moved="build/7e-moved.cct";
  auto& inst=p->instruments[3];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  fillSample(inst.chip.sample,2,320);
  CHECK(missingProjectAudio(*p)==-1);
  REQUIRE(projectSaveNewCopy(p.get(),song.c_str())==0);
  const auto original=readFile(song.c_str());
  REQUIRE(backupSong(song));
  REQUIRE(readable(backup));
  inst.chip.sample.data[0]=123;
  CHECK(projectSaveNewCopy(p.get(),song.c_str())!=0);
  CHECK(readFile(song.c_str())==original);
  REQUIRE(projectSave(p.get(),song.c_str())==0);
  REQUIRE(std::rename(song.c_str(),moved)==0);
  REQUIRE(projectLoad(opened.get(),moved)==0);
  CHECK(missingProjectAudio(*opened)==-1);
  checkSample(inst.chip.sample,opened->instruments[3].chip.sample);
  auto bytes=readFile(moved);
  auto wav=bytes.find("RIFF");
  REQUIRE(wav!=std::string::npos);
  REQUIRE(wav+44<bytes.size());
  bytes[wav+44]^=1;
  std::ofstream(moved,std::ios::binary).write(bytes.data(),bytes.size());
  CHECK(projectLoad(damaged.get(),moved)!=0);
  CHECK(std::string(projectFileError).find("instrument 03")!=std::string::npos);
  CHECK(readFile(backup.c_str())==original);
  REQUIRE(projectLoad(restored.get(),backup.c_str())==0);
  CHECK(restored->instruments[3].chip.sample.data[0]==320);
  std::remove(moved);
  std::remove(backup.c_str());
}

TEST_CASE("AMBR 7e recovery copy keeps unresolved references without touching existing files") {
  fillFXNames();
  auto p=newProject(), reopened=newProject();
  const char* copy="build/tests/7e-recovery.cct";
  auto& inst=p->instruments[11];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  std::strcpy(inst.chip.sample.path,"missing-7e.wav");
  REQUIRE(projectSaveNewCopy(p.get(),copy)==0);
  REQUIRE(projectLoad(reopened.get(),copy)==0);
  CHECK(missingProjectAudio(*reopened)==11);
  CHECK(std::string(reopened->instruments[11].chip.sample.path)=="missing-7e.wav");
  CHECK(projectSaveNewCopy(p.get(),copy)!=0);
  std::remove(copy);
}
