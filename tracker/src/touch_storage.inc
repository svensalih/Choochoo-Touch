// Included by app.cpp. Only the SDL thread opens or changes projects and samples.
#include "export_path.h"
#include "synth/sample_voice.h"
#include "touch_backup.h"
void androidStorage(int kind,const char* name);
bool takeStorageChoice(int& action,std::string& value);
static std::string songFile;
void touchSongFile(const char* path) {
  songFile.clear();
  const char* ext=path ? strrchr(path,'.'):nullptr;
  if (ext && !strcasecmp(ext,".cct") && (ext-path<4 || strncasecmp(ext-4,".bak",4))) {
    songFile=path;
    androidStorage(0,path); // remember only successful native opens and saves
  }
}

static void songMenu() {
  androidStorage(songFile.empty()?1:readable(songFile+".bak.cct")?3:2,appSettings.projectFilename);
}

static bool saveNamedFile(int action,const std::string& name) {
  char root[PATH_LENGTH+1];
  if (name.empty() || name.size()>FILENAME_LENGTH ||
      name.find_first_not_of(" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-")!=std::string::npos ||
      fileGetDefaultDirectory(root,sizeof(root))) return false;
  bool song=action==2;
  std::string folder=std::string(root)+(song?"/projects":"/samples/Recordings");
  std::string path=folder+"/"+name+(song?".cct":".wav");
  if (path.size()>PATH_LENGTH || fileCreateDirectoryRecursive(folder.c_str())) return false;
  if (readable(path)) {
    screenMessage(MESSAGE_TIME_ERROR,"Name already used");
    return true;
  }
  if (song) {
    if (projectSave(&chipnomadState->project,path.c_str())) return false;
    snprintf(appSettings.projectFilename,sizeof(appSettings.projectFilename),"%s",name.c_str());
    snprintf(appSettings.projectPath,sizeof(appSettings.projectPath),"%s",folder.c_str());
    touchSongFile(path.c_str());
    exportResetFolderTracking();
    projectModified=0;
    settingsSave();
  } else {
    auto& inst=chipnomadState->project.instruments[cInstrument];
    char error[128];
    if (sampleSaveWav16(&inst.chip.sample,path.c_str(),error,sizeof(error))) return false;
    if (action==7) fileExportDocument(path.c_str(),"audio/wav");
  }
  screenMessage(MESSAGE_TIME,"Saved %s",name.c_str());
  return true;
}

static bool storageAction(int action,const std::string& value) {
  if (action==1) {
    if (songFile.empty() || !backupSong(songFile) || projectSave(&chipnomadState->project,songFile.c_str())) return false;
    projectModified=0;
    screenMessage(MESSAGE_TIME,"Saved");
  } else if (action==3 || action==4) {
    bool restore=action==4;
    std::string path=restore?songFile+".bak.cct":value;
    if (!readable(path) || projectLoadFromPath(path.c_str())) return false;
    if (restore) {
      touchSongFile(nullptr); // force Save As for a recovered copy
      appSettings.projectFilename[0]=0;
      projectModified=1;
    }
    screenSetup(&screenSong,0);
  } else if (action==6) {
    auto& inst=chipnomadState->project.instruments[cInstrument];
    if (value.empty() || value.size()>PROJECT_INSTRUMENT_NAME_LENGTH ||
        !editHistoryCaptureInstrument(cInstrument)) return false;
    snprintf(inst.name,sizeof(inst.name),"%s",value.c_str());
    projectModified=1;
  } else return saveNamedFile(action,value);
  return true;
}
