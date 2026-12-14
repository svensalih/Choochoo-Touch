// Included in app.cpp so touch commands share the tracker's input lifecycle.
#include "touch_panel.h"
static const AppScreen* detailed;
#include "screens/screen_audio_input.h"
#include "screens/screen_project.h"

void touchTitleChoice(int);
bool touchCanContinue();
void touchCreateSampler();
void touchLoadSample();
void touchExternalSource();
bool touchTakeActive();
const char* touchTakeLabel();

namespace touch {
static int octave = 4;
static bool extraControls;
static void enterNote(int,int);
static void transport(int);
static bool mainPage() {
  if (!appHasProject() || charEditIsOpen()) return false;
  return currentScreen == &screenSong || currentScreen == &screenChain ||
    currentScreen == &screenPhrase || currentScreen == &screenInstrument ||
    currentScreen == &screenMixer || currentScreen == &screenSampleSettings ||
    currentScreen == &screenSettings || currentScreen == &screenProject ||
    currentScreen == &screenGroovebox;
}

bool selected(int id) {
  if (currentScreen == &screenTitle) return false;
  if (id == 0) return currentScreen == &screenSong || currentScreen == &screenChain;
  if (id == 1) return currentScreen == &screenPhrase;
  if (id == 2) return currentScreen == &screenSampleSettings;
  if (id == 3) return currentScreen == &screenInstrument;
  if (id == 4) return currentScreen == &screenMixer;
  return id == 30 && appHasProject() && chipnomadGetPlaybackStatus(chipnomadState)->isPlaying;
}

const char* label(int id) {
  if (currentScreen==&screenSettings && id==8) return appSettings.autoNormalize ? "Norm On":"Norm Off";
  if (currentScreen==&screenInstrument && detailed==currentScreen && !charEditIsOpen()) {
    if (id==32) return extraControls ? "Hide":"Tools";
    if (!extraControls && id!=33) return "";
  }
  if (id == 33 && detailed == currentScreen && detailed) return "Done";
  if (currentScreen == &screenTitle) {
    if (id == 10 && touchCanContinue()) return "Resume";
    if (id == 11) return "Open";
    if (id == 12) return "New";
    return "";
  }
  static const char* const base[] = {
    "Song","Phrase","Sample","Instr","Mixer",
    "Project","Chain","Inputs","Settings","",
    "Files","Undo","Redo","Play all","",
    "Page -","Page +","Above","Below","",
    "Prev","Next","Field -","Field +","",
    "Edit","-","+","Clear","",
    "Play","Stop","Back","Options"
  };
  if (id < 0 || id >= 34) return "";
  if (currentScreen == &screenAudioInput) {
    if (id == 2) return "Sample";
    if (id == 5) return "List";
    if (id == 6) return "Refresh";
    if (id >= 10 && id <= 13 && id-10 < audioInputManager.deviceCount()) {
      static char input[10];
      snprintf(input,sizeof(input),"%s %d",audioInputManager.armedDeviceIndex(0)==id-10 ?
        "Off" : "Arm",id-9);
      return input;
    }
  }
  if (!mainPage() && (id < 15 || id == 33)) return "";
  if (currentScreen == &screenSampleSettings && id == 28) return "";
  if (id == 18 && currentScreen == &screenSong) {
    static char bpm[12];
    snprintf(bpm,sizeof(bpm),"%d BPM",(int)(chipnomadState->project.tickRate * 2.5f + 0.5f));
    return bpm;
  }

  if (currentScreen == &screenPhrase && id >= 5 && id < 20) {
    static const char* const notes[] = {"C","C#","D","D#","","E","F","F#","G","","G#","A","A#","B",""};
    static char name[5];
    snprintf(name, sizeof(name), "%s%d", notes[id-5], octave);
    return name;
  }
  if (currentScreen == &screenPhrase && id == 32) return "Oct -";
  if (currentScreen == &screenPhrase && id == 33) return "Oct +";
  if (currentScreen == &screenInstrument) {
    if (id == 15) return "Inst -";
    if (id == 16) return "Inst +";
    if (id == 17) return "Pool";
    if (id == 18) return chipnomadState->project.instruments[cInstrument].type == InstrumentType::none ?
      "+Sample" : "Table";
  }
  if (currentScreen == &screenSampleSettings) {
    if (touchTakeActive() && id != 16 && id != 30 && id != 31) return "";
    if (id == 15) return "Source";
    if (id == 17) return "Mic/USB";
    if (id == 18) return "Load WAV";
    if (id == 16) return touchTakeLabel();
    if (id == 11 || id == 12) return "";
  }
  return base[id];
}

static void command(int keys) {
  appInput(1,keys,1);
  appInput(0,0,0);
}

static void openSampler() {
  auto& p = chipnomadState->project;
  int empty = -1;
  for (int i=0; i<PROJECT_MAX_INSTRUMENTS; ++i) {
    const int slot = (i+cInstrument) % PROJECT_MAX_INSTRUMENTS;
    const auto type = p.instruments[slot].type;
    if (type == InstrumentType::Sample) {
      screenSetup(&screenSampleSettings,slot);
      return;
    }
    if (type == InstrumentType::none && empty < 0) empty = slot;
  }
  if (empty < 0) { screenMessage(MESSAGE_TIME_ERROR,"No free instrument"); return; }
  screenSetup(&screenInstrument,empty);
  screenMessage(MESSAGE_TIME,"Tap +Sample to create sampler");
}

void press(int id) {
  if (currentScreen==&screenSettings && id==8) {
    appSettings.autoNormalize=!appSettings.autoNormalize;
    if (settingsSave()) screenMessage(MESSAGE_TIME_ERROR,"Settings save failed");
    else screenMessage(MESSAGE_TIME,appSettings.autoNormalize ? "Auto Normalize -1 dBFS":"Auto Normalize off");
    currentScreen->fullRedraw();
    return;
  }
  if (currentScreen==&screenInstrument && detailed==currentScreen && id==32 && !charEditIsOpen()) {
    extraControls=!extraControls;
    return;
  }
  if (id == 33 && detailed == currentScreen && detailed) { detailed=nullptr; currentScreen->fullRedraw(); return; }
  if (!currentScreen || !*label(id)) return;
  if (currentScreen == &screenTitle) { touchTitleChoice(id-10); return; }
  if (currentScreen == &screenAudioInput && id == 2) {
    openSampler();
    return;
  }
  if (currentScreen == &screenAudioInput && id < 15) {
    const int row = id < 10 ? 2 : 4 + id - 10;
    screenTouchTap(id == 5 ? 0 : id == 6 ? 10 : 28, row + screenScopeRows(currentScreen));
    return;
  }
  if (id == 18 && currentScreen == &screenSong) {
    screenSetup(&screenProject,0);
    screenApplyPending();
    screenTouchTap(13,projectRowY(4));
    return;
  }
  if (selected(id) && id < 5 && !(id == 0 && currentScreen == &screenChain)) return;
  if (currentScreen == &screenPhrase) {
    if (id >= 5 && id < 20) {
      int note = 12*octave + (id/5-1)*4 + id%5;
      if (note >= chipnomadState->project.pitchTable.length) {
        screenMessage(MESSAGE_TIME_ERROR,"Note outside pitch table");
        return;
      }
      enterNote(6,note);
      return;
    }
    if (id == 32 || id == 33) {
      octave = std::clamp(octave + (id == 32 ? -1 : 1),0,7);
      currentScreen->fullRedraw();
      return;
    }
  }
  if (currentScreen == &screenInstrument && id >= 15 && id <= 18) {
    if (id == 15 || id == 16) command(keyOpt | (id == 15 ? keyLeft : keyRight));
    else if (id == 17) command(keyShift | keyDown);
    else if (chipnomadState->project.instruments[cInstrument].type == InstrumentType::none)
      touchCreateSampler();
    else command(keyShift | keyRight);
    return;
  }
  if (currentScreen == &screenSampleSettings) {
    if (id == 17) { touchExternalSource(); return; }
    if (id == 18) {
      command(keyOpt);
      screenApplyPending();
      touchLoadSample();
      return;
    }
    if (id == 15 || id == 16) {
      screenTouchTap(id == 15 ? 6 : 0, screenScopeRows(currentScreen)+(id == 15 ? 2 : 3));
      appPublishProjectEdit();
      return;
    }
    // Finalize a take through the original exit path before changing tabs.
    if (id <= 10) { command(keyOpt); screenApplyPending(); }
  }
  switch (id) {
    case 0: screenSetup(&screenSong,0); break;
    case 1: case 6: {
      auto& p = chipnomadState->project;
      int ref = p.song[*pSongRow][*pSongTrack];
      if (ref == EMPTY_VALUE_16) {
        screenSetup(&screenSong,0);
        screenMessage(MESSAGE_TIME_ERROR,"Select a song cell and tap Edit");
      } else if (p.viewMode == ViewMode::classic && !canonicalSimplifiedActive &&
                 (id == 6 || ref >= PROJECT_MAX_CHAINS || *pChainRow < 0 || *pChainRow >= 16 ||
                  p.chains[ref].rows[*pChainRow].phrase == EMPTY_VALUE_16)) {
        screenSetup(&screenChain,-1);
        if (id == 1) screenMessage(MESSAGE_TIME,"Tap Edit to add a phrase");
      } else screenSetup(&screenPhrase,-1);
      break;
    }
    case 2: openSampler(); break;
    case 3: screenSetup(&screenInstrument,cInstrument); break;
    case 4: screenSetup(&screenMixer,0); break;
    case 5: screenSetup(&screenProject,0); break;
    case 7: screenSetup(&screenAudioInput,0); break;
    case 8: screenSetup(&screenSettings,0); break;
    case 10: screenSetup(&screenManage,0); break;
    case 11: case 12:
      if (id == 11 ? editHistoryUndo() : editHistoryRedo()) {
        appPublishProjectEdit();
        currentScreen->fullRedraw();
      }
      break;
    case 13: command(keyShift|keyPlay); break;
    case 15: command(keyShift|keyLeft); break;
    case 16: command(keyShift|keyRight); break;
    case 17: command(keyShift|keyUp); break;
    case 18: command(keyShift|keyDown); break;
    case 20: command(keyUp); break;
    case 21: command(keyDown); break;
    case 22: command(keyLeft); break;
    case 23: command(keyRight); break;
    case 25: command(keyEdit); break;
    case 26: command(keyEdit|keyLeft); break;
    case 27: command(keyEdit|keyRight); break;
    case 28: command(keyEdit|keyOpt); break;
    case 30: if (appHasProject()) transport(0); break;
    case 31:
      if (currentScreen == &screenSampleSettings && (touchTakeActive() || sampleLazyPlaybackActive))
        screenTouchTap(0,3+screenScopeRows(currentScreen));
      if (appHasProject()) chipnomadQueuePlaybackStop(chipnomadState);
      break;
    case 32: if (mainPage() && currentScreen != &screenSampleSettings) screenSetup(&screenSong,0);
             else command(keyOpt);
             break;
    case 33: command(keyOpt); break;
  }
}
}
