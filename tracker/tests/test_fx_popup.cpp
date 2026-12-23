#include "touch_fx_values.h"
#include <algorithm>
#include <cstring>
#include "doctest.h"
#include "chipnomad_lib.h"
#include "send_gain.h"
#include "synth/multimode_filter.h"
#include "touch_panel.h"
#include "corelib_gfx.h"
#include "screens.h"
#include "monk_patch.h"
#include "help.h"
#include "mocks/app_ui_mock.h"
#include <set>
#include <string>

namespace {
struct PopupSession {
  ChipNomadState* oldState = chipnomadState;
  const AppScreen* oldScreen = currentScreen;
  int oldOffset = gfxGetContentRowOffset();
  PopupSession() {
    chipnomadState = chipnomadCreate();
    screensInitAll();
    currentScreen = &screenPhrase;
    *pSongTrack = 3;
  }
  ~PopupSession() {
    chipnomadDestroy(chipnomadState);
    chipnomadState = oldState;
    currentScreen = oldScreen;
    gfxSetContentRowOffset(oldOffset);
  }
};

void checkPopup(FXId command, int table, int offset) {
  gfxClear();
  // Adjacent track information must survive the popup draw.
  mockGfxCells[8][36] = '#';
  fxEditFullDraw(command, 0, table);
  REQUIRE(mockCursorY >= 6);
  CHECK(std::string(mockGfxCells[5], 35) == std::string(35, ' '));
  REQUIRE(mockCursorY <= 18 - offset);
  REQUIRE(mockCursorX >= 1);
  REQUIRE(mockCursorX + mockCursorWidth <= 34);
  CHECK(mockTextRight <= 34);
  CHECK(mockTextBottom <= 18 - offset);
  CHECK(mockGfxCells[8][36] == '#');
  FXCell selected{FX_ID_EMPTY, 73}, last{};
  fxEditInput(0, 1, &selected, &last);
  CHECK(selected.command == command);
  CHECK(std::string(&mockGfxCells[mockCursorY][mockCursorX], 3) == fxNames[command].name);
  CHECK(std::string(mockGfxCells[19 - offset], 35) == std::string(35, ' '));
}
}

TEST_CASE("Lane FX popup keeps every existing engine and insert command visible") {
  PopupSession session;
  auto& project = chipnomadState->project;
  int engines = 0;
  for (int type = 1; type < int(InstrumentType::totalCount); ++type) {
    if (type == 14 || type == 15) continue; // Reserved project IDs.
    ++engines;
    getInstrumentFunctions(InstrumentType(type)).init(&project.instruments[0]);
    for (int offset : {0, 2}) for (int table : {0, 1}) {
      gfxSetContentRowOffset(offset);
      for (int module = 0; module < insertModuleCount; ++module) {
        insertSelect(&project.trackInserts[3][0], module);
        insertSelect(&project.trackInserts[3][1], module);
        fxEditFullDraw(fxARP, 0, table);
        std::set<FXId> seen;
        for (int step = 0; step < fxTotalCount; ++step) {
          FXCell selected{FX_ID_EMPTY, 73}, last{};
          fxEditInput(0, 1, &selected, &last);
          if (!seen.insert(selected.command).second) break;
          CAPTURE(type); CAPTURE(module); CAPTURE(offset); CAPTURE(table); CAPTURE(selected.command);
          checkPopup(selected.command, table, offset);
          fxEditInput(keyEdit | keyRight, 1, &selected, &last);
        }
        CHECK(seen.size() > 20);
        for (int slot = 0; slot < 2; ++slot)
          for (int parameter = 0; parameter < insertDescriptor(module).count; ++parameter)
            CHECK(seen.count(fxF11 + slot * 8 + parameter) == 1);
      }
    }
  }
  CHECK(engines == int(InstrumentType::totalCount) - 3);
}

TEST_CASE("Lane FX group spacing stays compact when switching help types") {
  PopupSession session;
  auto& project = chipnomadState->project;
  getInstrumentFunctions(InstrumentType::DX7).init(&project.instruments[0]);
  insertSelect(&project.trackInserts[3][0], insertRotary);
  insertSelect(&project.trackInserts[3][1], insertCompressor);
  for (FXId fx : {FXId(fxARP), FXId(fxOL1), FXId(fxOAR), FXId(fxM44), FXId(fxF11), FXId(fxF26)}) {
    CAPTURE(fx);
    getInstrumentFunctions(fx == fxOAR ? InstrumentType::OPL2 : InstrumentType::DX7).init(&project.instruments[0]);
    checkPopup(fx, 0, 0);
    CHECK(std::string(mockGfxCells[6], 13) == " Sequencer FX");
    bool end = false;
    for (int row = 6; row <= 18; ++row) {
      bool blank = std::string(mockGfxCells[row], 34) == std::string(34, ' ');
      if (blank) end = true;
      else CHECK_FALSE(end);
    }

  }
}

TEST_CASE("Extended sequencer IDs and DigiSophie have their own FX help") {
  PopupSession session;
  getInstrumentFunctions(InstrumentType::DigiSophie).init(&chipnomadState->project.instruments[0]);
  for (FXId fx : {FXId(fxEUC), FXId(fxREP), FXId(fxRTO), FXId(fxNTH)}) {
    REQUIRE(fx > 255);
    FXCell cell{fx, 0x4f}, last{};
    CHECK(std::string(helpFXHint(cell, 0, 0)).find("Kill") == std::string::npos);
    CHECK(std::string(helpFXHint(cell, 0, 0)).find("table") == std::string::npos);
    fxEditFullDraw(fx, 0, 0);
    CHECK(std::string(mockGfxCells[1], 35).find(
      fx == fxEUC ? "Euclidean" : fx == fxNTH ? "Nth" : "Repeat") != std::string::npos);
    editFXValue(CellEditAction::increase, &cell, &last, 0, 0);
    CHECK(std::string(screenGetActiveMessage()).find(
      fx == fxEUC ? "EUC" : fx == fxNTH ? "NTH" : "Repeat") != std::string::npos);
  }
  for (FXId fx : {FXId(fxDMD), FXId(fxDTO), FXId(fxDNO), FXId(fxDFM), FXId(fxDDR)}) {
    CHECK(std::string(helpFXDescription((FX)fx, 0)).find("DigiSophie") == 0);
    CHECK(std::string(helpFXHint(FXCell{fx, 64}, 0, 0)).find("DigiSophie") == 0);
  }
  getInstrumentFunctions(InstrumentType::DrumSynth).init(&chipnomadState->project.instruments[0]);
  CHECK(std::string(helpFXDescription(fxDTO, 0)).find("Bogie Tone") == 0);
}

TEST_CASE("NTH footer hints describe musician-facing loop rules") {
  PopupSession session;
  CHECK(std::string(helpFXHint(FXCell{fxNTH, 0x02}, 0, 0)) == "NTH L off / R every 2");
  CHECK(std::string(helpFXHint(FXCell{fxNTH, 0x94}, 0, 0)) == "NTH L 1&3 / R every 4");
  CHECK(std::string(helpFXHint(FXCell{fxNTH, 0xbc}, 0, 0)) == "NTH L 5-8 / R 7+");
  CHECK(std::string(helpFXHint(FXCell{fxNTH, 0x00}, 1, 0)) == "NTH table: reset counter");
  CHECK(std::string(helpFXHint(FXCell{fxNTH, 0x03}, 1, 0)) ==
        "NTH table: left every 4 loops");
}

TEST_CASE("Transition and modulation footer hints explain curves targets and selected slots") {
  PopupSession session;
  for (int table : {0, 1}) {
    for (int value : {0, 0x7f, 0x80, 0x81, 0xff}) {
      const std::string hint = helpFXHint(FXCell{fxBEG, uint8_t(value)}, table, EMPTY_VALUE_8);
      CHECK(hint.find(value < 0x80 ? "ease-out" : value == 0x80 ? "linear" : "ease-in") != std::string::npos);
      CHECK(hint.find("END") != std::string::npos);
      CHECK(hint.find("same col") != std::string::npos);
      CHECK(hint.size() <= 40);
    }
    for (FXId command : {FXId(fxMRT), FXId(fxMKL)}) {
      for (int value : {0, 0xf0})
        CHECK(std::string(helpFXHint(FXCell{command, uint8_t(value)}, table, 0)).find("no mods selected") != std::string::npos);
      for (int slot = 0; slot < 4; ++slot)
        CHECK(std::string(helpFXHint(FXCell{command, uint8_t(1u << slot)}, table, 0)).find(
          "mods " + std::to_string(slot + 1)) != std::string::npos);
      for (int value : {5, 0xf5})
        CHECK(std::string(helpFXHint(FXCell{command, uint8_t(value)}, table, 0)).find("1+3") != std::string::npos);
      const std::string all = helpFXHint(FXCell{command, 15}, table, 0);
      CHECK(all.find("1+2+3+4") != std::string::npos);
      CHECK(all.find(command == fxMRT ? "no note retrig" : "until trigger/MRT") != std::string::npos);
      CHECK(all.size() <= 40);
    }
  }
}

TEST_CASE("Editing new FX values updates the bottom-screen message in phrases and tables") {
  PopupSession session;
  for (int table : {0, 1}) {
    for (FXCell cell : {FXCell{fxBEG, 0x7f}, FXCell{fxEND, 0xdf},
                        FXCell{fxMRT, 4}, FXCell{fxMKL, 14}}) {
      FXCell last{};
      editFXValue(CellEditAction::increase, &cell, &last, table, EMPTY_VALUE_8);
      const std::string message = screenGetActiveMessage();
      CHECK_FALSE(message.empty());
      CHECK(message.size() <= 40);
      switch (cell.command) {
        case fxBEG: CHECK(message.find("linear") != std::string::npos); break;
        case fxEND: CHECK(message.find("E0: same-column FX target") != std::string::npos); break;
        case fxMRT: CHECK(message.find("1+3") != std::string::npos); break;
        case fxMKL: CHECK(message.find("1+2+3+4") != std::string::npos); break;
      }
    }
  }
}

TEST_CASE("Lane FX popup bounds context-dependent modulation and drum help") {
  PopupSession session;
  auto& instrument = chipnomadState->project.instruments[0];
  getInstrumentFunctions(InstrumentType::DrumSynth).init(&instrument);
  for (int model = 0; model < int(DrumSynthEngine::totalCount); ++model) {
    instrument.chip.drumSynth.engine = DrumSynthEngine(model);
    const auto* definition = getInstrumentDefinition(instrument.type);
    for (int n = 0; n < definition->fxCount; ++n) {
      FXId command = definition->fxList[n].fx;
      if (instrumentFXAvailableForInstrument(&instrument, command)) checkPopup(command, 0, 0);
    }
  }
  for (int type = 0; type < int(ModulationType::totalCount); ++type) {
    for (auto& modulation : instrument.modulation) modulation.type = ModulationType(type);
    for (int command = fxM1A; command <= fxM44; ++command) checkPopup(command, 1, 0);
  }
}

TEST_CASE("Lane FX long groups scroll and use the same grid for drawing and navigation") {
  PopupSession session;
  auto& instrument = chipnomadState->project.instruments[0];
  getInstrumentFunctions(InstrumentType::AChChid).init(&instrument);
  FXCell selected{}, last{};
  fxEditFullDraw(fxASL, 0, 0);
  fxEditInput(keyEdit | keyDown, 1, &selected, &last);
  fxEditInput(0, 1, &selected, &last);
  CHECK(selected.command == fxAEM); // Ninth command wraps at the sidebar boundary.
  CHECK(mockCursorX == 1);
  fxEditInput(keyEdit | keyUp, 1, &selected, &last);
  fxEditInput(0, 1, &selected, &last);
  CHECK(selected.command == fxASL);

  // Exercise the viewport with a deliberately tall existing group, without
  // introducing fake commands or relying on today's largest synth catalogue.
  struct Columns {
    int saved = fxGroups[0].columns;
    ~Columns() { fxGroups[0].columns = saved; }
  } columns;
  fxGroups[0].columns = 1;
  checkPopup(fxARP, 0, 0);
  CHECK(mockGfxCells[18][34] == 'v');
  checkPopup(fxPAN, 0, 0);
  CHECK(mockGfxCells[6][34] == '^');
  fxEditInput(keyEdit | keyUp, 1, &selected, &last);
  fxEditInput(0, 1, &selected, &last);
  CHECK(selected.command == fxSLE);
  CHECK(mockCursorY <= 18);
  for (int step = 0; step < fxTotalCount && selected.command != fxRSN; ++step) {
    fxEditInput(keyEdit | keyRight, 1, &selected, &last);
    fxEditInput(0, 1, &selected, &last);
  }
  fxEditInput(0, 1, &selected, &last);
  CHECK(selected.command == fxRSN);
  CHECK(mockGfxCells[6][34] == ' '); // New group returns to the compact origin.
}

TEST_CASE("Lane FX uses the available width while keeping modulation slots together") {
  PopupSession session;
  getInstrumentFunctions(InstrumentType::SoundFont).init(&chipnomadState->project.instruments[0]);
  for (int offset : {0, 2}) {
    gfxSetContentRowOffset(offset);
    checkPopup(fxRSN, 0, offset);
    const int trackRow = mockCursorY;
    checkPopup(fxTPN, 0, offset);
    CHECK(mockCursorY == trackRow);
    CHECK(mockCursorX == 17);
    checkPopup(fxM1A, 0, offset);
    const int modRow = mockCursorY;
    checkPopup(fxM14, 0, offset);
    CHECK(mockCursorY == modRow);
    CHECK(mockCursorX == 17);
    checkPopup(fxM2A, 0, offset);
    CHECK(mockCursorY == modRow + 1);
    CHECK(mockCursorX == 1);
  }
}

extern int currentGroup;
FXGroup* getVisibleGroup(int visibleIdx, InstrumentType instType);
TEST_CASE("MONK exposes all sixteen controls together without a duplicate envelope group") {
  PopupSession session;
  getInstrumentFunctions(InstrumentType::Monk).init(&chipnomadState->project.instruments[0]);
  for (int offset : {0, 2}) for (int table : {0, 1}) {
    gfxSetContentRowOffset(offset);
    for (const auto& control : monkControls) {
      checkPopup(control.fx, table, offset);
      auto* group = getVisibleGroup(currentGroup, InstrumentType::Monk);
      REQUIRE(group != nullptr);
      CHECK(group->instType == InstrumentType::Monk);
      CHECK(group->count == 16);
      CHECK(group->columns == 8);
    }
    checkPopup(fxTDC, table, offset);
    FXCell selected{}, last{};
    fxEditInput(keyEdit | keyLeft, 1, &selected, &last);
    fxEditInput(0, 1, &selected, &last);
    CHECK(selected.command == (table ? fxTPN : fxEUC)); // Track FX directly precedes Trigger FX.
  }
}

int touchFXList(uint8_t,int,int*,int);
const char* touchFXName(uint8_t,FXId);
void touchFXLimits(uint8_t,FXId,int&,int&);
namespace touchFxTest {
using touch::scale;
enum class Dock { closed };
static Dock tools;
static int stepField;
static int touchPhraseIndex(){return 0;}
static void touchSelectStep(int,int){}
static uint8_t touchFXInstrument(int){return 0;}
static void touchInvalidate(){}
static void appPublishProjectEdit(){}
static void transport(int){}
static void silence(){}
static void hearFX(int,int,uint8_t,FXCell,bool,bool){}
static const char* number(const char* fmt,int n) {
  static char text[48]; snprintf(text,sizeof(text),fmt,n); return text;
}
static bool touchWriteFX(int phrase,int row,int lane,FXCell value) {
  chipnomadState->project.phrases[phrase].rows[row].fx[lane]=value;
  return true;
}
#include "touch_fx.inc"
}

TEST_CASE("Touch FX offers the original groups and keeps the full command ID") {
  PopupSession session;
  auto& project=chipnomadState->project;
  auto& editor=touchFxTest::fxEditor;
  std::set<int> commands;
  for (int type=1;type<int(InstrumentType::totalCount);++type) {
    if (type==14 || type==15) continue;
    getInstrumentFunctions(InstrumentType(type)).init(&project.instruments[0]);
    insertSelect(&project.trackInserts[3][0],insertRotary);
    insertSelect(&project.trackInserts[3][1],insertCompressor);
    int groups[fxTotalCount],items[fxTotalCount];
    int count=touchFXList(0,-1,groups,fxTotalCount);
    REQUIRE(count>=2);
    std::set<int> available;
    for (int g=0;g<count;g++) {
      int n=touchFXList(0,groups[g],items,fxTotalCount);
      REQUIRE(n>0);
      for (int i=0;i<n;++i) {
        REQUIRE(items[i]<fxTotalCount);
        CHECK(std::string(editor.title(items[i])).size()>4);
        editor.instrument=0;
        editor.value={FXId(items[i]),0};
        touchFXLimits(0,editor.value.command,editor.low,editor.high);
        CHECK(std::string(editor.helpLine(2)).size()>0);
        available.insert(items[i]);
        commands.insert(items[i]);
      }
    }
    CHECK(available.count(fxTBL));
    CHECK(available.count(fxTBX));
    CHECK(available.count(fxTIC));
    if (type==int(InstrumentType::Sample)) CHECK(available.count(fxSLP));
  }
  CHECK(*commands.rbegin()>255);
}

TEST_CASE("Touch FX live keypad, exit and erase keep the two neighbouring lanes") {
  PopupSession session;
  auto& project=chipnomadState->project;
  getInstrumentFunctions(InstrumentType::Sample).init(&project.instruments[0]);
  auto& editor=touchFxTest::fxEditor;
  auto& step=project.phrases[0].rows[15];
  step.note=48;
  step.fx[0]={fxTBL,12};
  step.fx[1]={FX_ID_EMPTY,0};
  step.fx[2]={fxTBX,140};
  editor.open(15,1,1);
  REQUIRE_FALSE(editor.numeric);
  editor.tap(2,0);
  REQUIRE(editor.group==0);
  CHECK(std::string(editor.text(2,0))=="ARP");
  editor.tap(2,0);
  REQUIRE(editor.help);
  CHECK_FALSE(editor.numeric);
  CHECK(step.fx[1].command==FX_ID_EMPTY);
  editor.tap(0,0);
  CHECK_FALSE(editor.help);
  CHECK(editor.group==0);
  CHECK(editor.value.command==FX_ID_EMPTY);
  editor.tap(2,1);
  REQUIRE(editor.numeric);
  editor.tap(5,1);
  editor.tap(6,1);
  editor.tap(6,1);
  CHECK(editor.value.value==255);
  CHECK(editor.phrase==0);
  CHECK(step.fx[1].command==fxARP);
  CHECK(step.fx[1].value==255);
  editor.open(15,1,2);
  REQUIRE(editor.numeric);
  editor.tap(8,0);
  CHECK(step.fx[1].value==254);
  editor.tap(14,2);
  CHECK(editor.phrase==-1);
  CHECK(step.fx[1].value==254);
  editor.open(15,1,2);
  editor.tap(12,0);
  CHECK(editor.phrase==0);
  CHECK(editor.numeric);
  CHECK(editor.cleared);
  editor.tap(12,1);
  CHECK(step.fx[1].command==FX_ID_EMPTY);
  editor.tap(5,1);
  CHECK(step.fx[1].command==fxARP);
  CHECK(step.fx[1].value==2);
  editor.open(15,1,3);
  CHECK(editor.phrase==-1);
  CHECK(step.fx[1].command==FX_ID_EMPTY);
  CHECK(step.fx[0].value==12);
  CHECK(step.fx[2].value==140);
  CHECK(step.note==48);
}

TEST_CASE("Touch FX help preserves the cell and signed pitch crosses zero") {
  PopupSession session;
  auto& project=chipnomadState->project;
  getInstrumentFunctions(InstrumentType::Sample).init(&project.instruments[0]);
  auto& editor=touchFxTest::fxEditor;
  auto& cell=project.phrases[0].rows[1].fx[0];
  cell={fxSPT,0};
  editor.open(1,0,1);
  editor.tap(2,0);
  editor.top=2;
  editor.tap(2,0);
  CHECK(cell.command==fxSPT);
  editor.tap(0,0);
  CHECK(editor.top==2);
  CHECK(editor.value.command==fxSPT);
  editor.tap(2,0);
  editor.tap(13,0);
  CHECK(editor.numeric);
  CHECK(cell.command==editor.entries[2]);
  cell={fxSPT,0};
  editor.open(1,0,2);
  editor.tap(1,0);
  REQUIRE(editor.help);
  CHECK(std::string(editor.text(2,0)).find("pitch")!=std::string::npos);
  editor.tap(0,0);
  CHECK_FALSE(editor.help);
  CHECK(cell.value==0);
  editor.tap(8,0);
  CHECK(cell.value==255);
  CHECK(editor.display(cell)==-1);
  editor.tap(3,0);
  CHECK(editor.display(cell)==1);
  editor.tap(3,0);
  editor.tap(8,2);
  CHECK(cell.value==0);
}

TEST_CASE("Touch FX send slider spans real amplitude and preserves typed bytes on both curves") {
  PopupSession session;
  auto& project=chipnomadState->project;
  getInstrumentFunctions(InstrumentType::Sample).init(&project.instruments[0]);
  auto& step=project.phrases[0].rows[1];
  step.note=48;
  auto& editor=touchFxTest::fxEditor;
  CHECK(std::string(touchFXName(0,fxDEL))=="Note delay (ticks)");
  for (int curve : {0,1}) for (auto cmd : {fxDSN,fxRSN}) {
    CAPTURE(curve);
    CAPTURE(cmd);
    project.perceptualEffects=curve;
    step.fx[0]={FX_ID_EMPTY,0};
    step.fx[1]={fxPAN,82};
    editor.open(1,0,1);
    editor.tap(3,0); // Track FX
    REQUIRE(editor.group>=0);
    int index=0;
    while (index<editor.count && editor.entries[index]!=cmd) ++index;
    REQUIRE(index<editor.count);
    editor.tap(2+index,0); // help must leave the cell untouched
    CHECK(step.fx[0].command==FX_ID_EMPTY);
    editor.tap(13,0);
    REQUIRE(step.fx[0].command==cmd);
    CHECK(std::abs(editor.sendLevel()-.5f)<.015f);
    CHECK(std::string(editor.text(3,0)).find('%')!=std::string::npos);
    int last=-1;
    for (int x=0;x<=255;++x) {
      editor.moveSlider(x,256);
      CHECK(editor.sliderPosition()>=last);
      CHECK(std::abs(editor.sliderPosition()-x)<=6);
      if (x==0 || x==255) CHECK(editor.value.value==x);
      last=editor.sliderPosition();
    }
    editor.tap(5,1);editor.tap(5,1);editor.tap(6,0); // type 224
    CHECK(step.fx[0].value==224);
    CHECK(std::string(editor.text(3,0))==(curve?"Send   58%":"Send   87%"));
    editor.open(1,0,2);
    CHECK(step.fx[0].value==224);
    editor.tap(12,0);
    CHECK(editor.sliderPosition()==0);
    CHECK(step.fx[0].command==FX_ID_EMPTY);
    CHECK(step.fx[1].value==82);
    editor.close();
  }
}

TEST_CASE("Sample FX expose frequency, model state and level without changing stored values") {
  PopupSession session;
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  inst.volume=201;
  auto& s=inst.chip.sample;
  s.filterCharacter=2;
  s.filterEnabled=0;
  s.filterCutoffHz=20000;
  s.filterResonance=72;
  auto& step=p.phrases[0].rows[2];
  step.note=48;
  auto& editor=touchFxTest::fxEditor;
  auto choose=[&](FXId cmd,int col) {
    step.fx[col]={FX_ID_EMPTY,0};
    editor.open(2,col,1);
    editor.group=1;
    editor.count=1;
    editor.entries[0]=cmd;
    editor.tap(2,1);
    REQUIRE(editor.numeric);
    REQUIRE(step.fx[col].command==cmd);
  };
  auto info=[&]{return std::string(editor.text(3,0));};
  choose(fxSVL,0);
  CHECK(step.fx[0].value==201);
  CHECK(info()=="Level   100 / 127");
  choose(fxSRS,1);
  CHECK(step.fx[1].value==72);
  CHECK(info().find("SCF 128")!=std::string::npos);
  choose(fxSCF,2);
  CHECK(step.fx[2].value==128);
  CHECK(info()=="Cutoff   "+std::to_string(int(filterCutoffFromControl(128)))+" Hz");
  editor.open(2,1,2);
  CHECK(info()=="Near 641 Hz");
  CHECK(std::string(editor.text(2,0))=="Emphasis   72 / 255");
  CHECK(std::string(editor.tip()).find("SCF to 128")!=std::string::npos);
  s.filterCharacter=0;
  CHECK(info().find("Filter off")!=std::string::npos);
  for (int model=0;model<=6;++model) {
    s.filterCharacter=model;
    int last=-1;
    for (int x=0;x<=255;++x) {
      editor.moveSlider(x,256);
      CHECK(editor.value.value>=last);
      CHECK(std::abs(editor.sliderPosition()-x)<=1);
      if (model==0 || model>=3 || x==0 || x==255) CHECK(editor.value.value==x);
      last=editor.value.value;
    }
  }
  s.filterCharacter=2;
  editor.moveSlider(128,256);
  CHECK(editor.value.value==128);
  s.ambrResonance=0;
  editor.moveSlider(128,256);
  CHECK(editor.value.value==136);
  s.ambrResonance=1;
  editor.tap(5,0); editor.tap(6,0); editor.tap(7,1); // 148
  CHECK(step.fx[1].value==148);
  CHECK(info()=="Near 641 Hz");
  CHECK(step.fx[2].value==128);
  editor.open(2,1,2);
  CHECK(editor.value.value==148);
  step.fx[2]={fxSRS,17};
  CHECK(info()=="Overridden by FX 3");
  editor.tap(12,0);
  CHECK(info().empty());
  CHECK(step.fx[1].command==FX_ID_EMPTY);
  CHECK(step.fx[2].value==17);
  editor.close();
}

TEST_CASE("7d groove selection skips gaps and requires an explicit stop") {
  PopupSession session;
  auto& p=chipnomadState->project;
  auto& editor=touchFxTest::fxEditor;
  auto& cell=p.phrases[0].rows[2].fx[1];
  p.grooves[0].speed[0]=6;
  p.grooves[2].speed[0]=0;
  p.grooves[2].speed[1]=7;
  p.grooves[3].speed[0]=0;
  p.grooves[3].speed[1]=EMPTY_VALUE_8;
  p.grooves[3].speed[2]=6;
  for (auto cmd : {fxGRV,fxGGR}) {
    cell={cmd,32}; // Older projects can address groove 0 by an alias.
    editor.open(2,1,2);
    CHECK(editor.high==31);
    CHECK(editor.sliderPosition()==0);
    CHECK(editor.display(cell)==0);
    editor.tap(12,1);
    CHECK(cell.value==32);
    editor.moveSlider(2,32);
    editor.apply(false,false);
    CHECK(cell.value==32);
    editor.moveSlider(1,32);
    editor.apply(false,true);
    CHECK(cell.value==32);
    CHECK(editor.pendingStop());
    CHECK(std::string(editor.text(3,0)).find(cmd==fxGRV?"stops track":"stops all")!=std::string::npos);
    CHECK(std::string(editor.text(12,1))=="Cancel");
    editor.tap(12,1);
    CHECK(editor.phrase==-1);
    CHECK(cell.value==32);
    editor.open(2,1,2);
    CHECK(std::string(editor.text(11,0))=="Next used   2");
    editor.tap(11,0);
    CHECK(cell.value==2);
    editor.tap(8,2);
    CHECK(editor.pendingStop());
    CHECK(cell.value==2);
    editor.tap(14,2);
    CHECK(cell.value==2);
    editor.open(2,1,2);
    editor.tap(5,2);
    editor.tap(5,0);
    CHECK(editor.display(editor.value)==31);
    CHECK(cell.value==2);
    CHECK(std::string(editor.text(13,0)).find("Apply")!=std::string::npos);
    editor.tap(13,0);
    CHECK(cell.value==31);
    CHECK_FALSE(editor.pendingStop());
    editor.tap(11,0);
    CHECK(cell.value==0);
    editor.tap(12,0);
    editor.tap(5,0);
    CHECK(editor.pendingStop());
    CHECK(cell.command==FX_ID_EMPTY);
    editor.tap(13,0);
    CHECK(cell.command==cmd);
    CHECK(cell.value==1);
    editor.close();
  }
}

TEST_CASE("7d Loop Start uses signed values for drag, keypad and stored bytes") {
  PopupSession session;
  auto& editor=touchFxTest::fxEditor;
  auto& cell=chipnomadState->project.phrases[0].rows[1].fx[0];
  cell={fxLST,255};
  editor.open(1,0,2);
  CHECK(editor.display(cell)==-1);
  CHECK(cell.value==255);
  CHECK(std::string(editor.text(2,0)).find("-1")!=std::string::npos);
  for (int x=0;x<256;x++) {
    editor.moveSlider(x,256);
    editor.apply(false,true);
    CHECK(editor.display(cell)==x-128);
    CHECK(editor.sliderPosition()==x);
    CHECK(cell.value==uint8_t(x-128));
  }
  editor.tap(8,1); // zero
  editor.tap(3,0); // sign before digits
  CHECK(cell.value==0);
  editor.tap(5,0);
  editor.tap(5,1);
  editor.tap(7,1);
  CHECK(editor.display(cell)==-128);
  editor.tap(9,0);
  CHECK(editor.display(cell)==-12);
  editor.tap(3,0);
  CHECK(editor.display(cell)==12);
  editor.close();
}

TEST_CASE("7d makeup warning follows the selected track and compressor slot only") {
  PopupSession session;
  auto& p=chipnomadState->project;
  auto& editor=touchFxTest::fxEditor;
  auto& cell=p.phrases[0].rows[1].fx[0];
  for (int slot : {0,1}) {
    insertSelect(&p.trackInserts[3][slot],insertCompressor);
    cell={slot ? fxF24:fxF14,0};
    editor.open(1,0,2);
    CHECK(std::string(editor.text(3,0))=="Makeup +0.0 dB");
    editor.moveSlider(255,256);
    editor.apply(false,true);
    CHECK(cell.value==255);
    CHECK(std::string(editor.text(3,0))=="Makeup +24.0 dB  Clip risk");
    CHECK(std::string(editor.tip()).find("Compressor")!=std::string::npos);
    *pSongTrack=2;
    CHECK(std::string(editor.text(3,0)).empty());
    *pSongTrack=3;
    insertSelect(&p.trackInserts[3][slot],insertSaturation);
    CHECK(std::string(editor.text(3,0)).empty());
    editor.close();
  }
}
