// Display over the current list so choosing an input cannot move the Phrase cursor.
static const char* savedSource() {
  int index=appSettings.audioInputArmed[0];
  return index>=0 && index<appSettings.audioInputDeviceCount ?
    appSettings.audioInputDeviceNames[index]:"";
}

static const char* sourceLabel() {
  static char text[64];
  const char* name=savedSource();
  snprintf(text,sizeof(text),"Input  %.22s",*name ? name:"Choose");
  return text;
}

static void openSources() {
  silence();
  audioInputManager.enumerate();
  sourceTop=0;
  sourceOwner=currentScreen;
}

static const char* sourceRow(int row) {
  if (!row) return "Recording input";
  if (row==1) return sourceLabel();
  if (row==13) return "Refresh";
  if (row==14) return "Cancel";
  if (row<2 || row>12) return "";
  int index=sourceTop+row-2;
  if (!audioInputManager.deviceCount() && row==2) return "No input found";
  char name[AUDIO_DEVICE_NAME_LENGTH+1]={};
  if (audioInputManager.deviceName(index,name,sizeof(name)) || !*name) return "";
  static char text[64];
  snprintf(text,sizeof(text),"%s%.32s",!strcmp(name,savedSource()) ? "> ":"",name);
  return text;
}

static void sourceTap(int row) {
  if (row==14) { sourceOwner=nullptr; return; }
  if (row==13) { openSources(); return; }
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
