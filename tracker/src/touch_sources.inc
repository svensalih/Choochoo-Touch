#include "touch_cable.h"
// Display over the current list so choosing an input cannot move the Phrase cursor.
static const char* savedSource() {
  int index=appSettings.audioInputArmed[0];
  return index>=0 && index<appSettings.audioInputDeviceCount ?
    appSettings.audioInputDeviceNames[index]:"";
}

static int resolvedSource() {
  const char* name=savedSource();
  return chooseRecordingInput(audioInputManager,*name ? name:nullptr);
}

static const char* sourceLabel() {
  char name[AUDIO_DEVICE_NAME_LENGTH+1]={};
  int index=resolvedSource();
  if (index==-2) return "Select input";
  if (index<0 || audioInputManager.deviceName(index,name,sizeof(name)))
    return *savedSource() ? "Input offline":"No input";
  return cableName(name) ? "Line In":"Mic";
}

static const char* inputLink() {
  const char* label=sourceLabel();
  if (!strcmp(label,"Mic")) return "Input  Mic >";
  if (!strcmp(label,"Line In")) return "Input  Line In >";
  if (!strcmp(label,"Select input")) return "Select input >";
  return *savedSource() ? "Input offline >":"No input >";
}

static bool resampleSources=false;
static void openSources() {
  resampleSources=false;
  silence();
  audioInputManager.disarmAll();
  audioInputManager.enumerate();
  sourceTop=0;
  sourceOwner=currentScreen;
}

static const char* sourceRow(int row) {
  if (!row) return "Recording";
  if (row==10) return appSettings.quickStop==2 ? "Start   Hold to record":
      appSettings.quickThreshold==-18 ? "Start   -18 dBFS":appSettings.quickThreshold==-42 ?
      "Start   -42 dBFS":"Start   -30 dBFS";
  if (row==11) return appSettings.quickStop==1 ? "Stop    Silence 1 s":
      appSettings.quickStop==2 ? "Stop    Release":"Stop    Manual";
  if (row==12) return appSettings.autoNormalize ? "Normalize   On":"Normalize   Off";
  if (row==1) return sourceLabel();
  if (row==13) return *savedSource() ? "Auto":"> Auto";
  if (row==14) return "Done";
  if (row<2 || row>12) return "";
  int index=sourceTop+row-2;
  if (!audioInputManager.deviceCount() && row==2) return "No input found";
  char name[AUDIO_DEVICE_NAME_LENGTH+1]={};
  if (audioInputManager.deviceName(index,name,sizeof(name)) || !*name) return "";
  static char text[64];
  snprintf(text,sizeof(text),"%s%s%.25s",index==resolvedSource() ? "> ":"",cableName(name)?"Line In  ":"",name);
  return text;
}

static void sourceTap(int row) {
  if (row==14) { sourceOwner=nullptr; return; }
  if (row==13) {
    audioInputManager.disarmAll();
    std::fill_n(appSettings.audioInputArmed,AUDIO_INPUT_MAX_ARMED,-1);
    audioInputManager.enumerate();
    if (settingsSave()) screenMessage(MESSAGE_TIME_ERROR,"Input setting not saved");
    sourceOwner=nullptr;
    return;
  }
  if (row>=10 && row<=12) {
    if (row==10) {
      if (appSettings.quickStop==2) appSettings.quickStop=0;
      else appSettings.quickThreshold=appSettings.quickThreshold==-42 ? -18:appSettings.quickThreshold-12;
    } else if (row==11) appSettings.quickStop=(appSettings.quickStop+1)%3;
    else appSettings.autoNormalize=!appSettings.autoNormalize;
    if (settingsSave()) screenMessage(MESSAGE_TIME_ERROR,"Settings save failed");
    return;
  }
  if (row<2 || row>12) return;
  int index=sourceTop+row-2;
  char name[AUDIO_DEVICE_NAME_LENGTH+1]={};
  if (audioInputManager.deviceName(index,name,sizeof(name)) || !*name) return;
  // Save a preference only. Opening a menu must not start microphone capture.
  audioInputManager.disarmAll();
  appSettings.audioInputDeviceCount=audioInputManager.deviceCount();
  for (int i=0;i<appSettings.audioInputDeviceCount;++i)
    audioInputManager.deviceName(i,appSettings.audioInputDeviceNames[i],AUDIO_DEVICE_NAME_LENGTH+1);
  std::fill_n(appSettings.audioInputArmed,AUDIO_INPUT_MAX_ARMED,-1);
  appSettings.audioInputArmed[0]=index;
  if (settingsSave()) screenMessage(MESSAGE_TIME_ERROR,"Input setting not saved");
  sourceOwner=nullptr;
}
