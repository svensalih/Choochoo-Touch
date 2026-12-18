#pragma once
#include <cstring>
// Prefix is determined by Android AudioDeviceInfo, never by product name.
inline bool cableName(const char* name) {
  return !strncmp(name,"USB | ",6) || !strncmp(name,"Wired | ",8) || !strncmp(name,"Line | ",7);
}
template<class Inputs>
int chooseCable(Inputs& inputs,const char* saved) {
  int single=-1,count=0,match=-1,matches=0;
  for (int i=0;i<inputs.deviceCount();++i) {
    char name[512]={};
    if (inputs.deviceName(i,name,sizeof(name)) || !cableName(name)) continue;
    single=i;
    ++count;
    if (saved && !strcmp(saved,name)) { match=i; ++matches; }
  }
  return count==1 ? single:matches==1 ? match:count ? -2:-1;
}

// A saved choice is binding. Do not select another source after a disconnect.
template<class Inputs>
int chooseRecordingInput(Inputs& inputs,const char* saved) {
  int match=-1;
  for (int i=0;i<inputs.deviceCount();++i) {
    char name[512]={};
    if (inputs.deviceName(i,name,sizeof(name))) continue;
    bool mic=!strncmp(name,"Mic | ",6);
    if (saved ? (strcmp(name,saved)!=0 || (!mic && !cableName(name))) : !mic) continue;
    // Android often exposes several built-in microphones. Auto uses the
    // first one only when there is no external source.
    if (!saved && match>=0) continue;
    if (match>=0) match=-2;
    else if (match==-1) match=i;
  }
  if (!saved) {
    int cable=chooseCable(inputs,nullptr);
    if (cable!=-1) return cable;
  }
  return match;
}
