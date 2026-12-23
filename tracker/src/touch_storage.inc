// Included by app.cpp. Only the SDL thread opens or changes projects and samples.
#include "export_path.h"
#include "synth/sample_voice.h"
#include "touch_backup.h"
#include "touch_export.h"
void androidStorage(int kind,const char* name);
bool takeStorageChoice(int& action,std::string& value);
static std::string songFile;
void touchSongFile(const char* path) {
  songFile.clear();
  const char* ext=path ? strrchr(path,'.'):nullptr;
  if (ext && !strcasecmp(ext,".cct") && (ext-path<4 || strncasecmp(ext-4,".bak",4))) {
    const int missing=missingProjectAudio(chipnomadState->project);
    if (missing>=0) screenMessage(MESSAGE_TIME_ERROR,"Missing audio in Instr %02d",missing);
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
  bool song=action==2 || action==14;
  std::string folder=std::string(root)+(song?"/projects":"/samples/Recordings");
  std::string path=folder+"/"+name+(song?".cct":".wav");
  if (path.size()>PATH_LENGTH || fileCreateDirectoryRecursive(folder.c_str())) return false;
  if (readable(path)) {
    screenMessage(MESSAGE_TIME_ERROR,"Name already used");
    return true;
  }
  if (song) {
    const int missing=missingProjectAudio(chipnomadState->project);
    if (missing>=0 && action!=14) {
      androidStorage(14,name.c_str());
      return true;
    }
    if (projectSaveNewCopy(&chipnomadState->project,path.c_str())) {
      screenMessage(MESSAGE_TIME_ERROR,"%s",projectFileError);
      return true;
    }
    if (missing>=0) {
      // Keep the active song, dirty flag and recovery target unchanged.
      androidStorage(0,path.c_str());
      screenMessage(MESSAGE_TIME_ERROR,"Copy saved - Instr %02d missing",missing);
      return true;
    }
    snprintf(appSettings.projectFilename,sizeof(appSettings.projectFilename),"%s",name.c_str());
    snprintf(appSettings.projectPath,sizeof(appSettings.projectPath),"%s",folder.c_str());
    touchSongFile(path.c_str());
    exportResetFolderTracking();
    projectModified=0;
    settingsSave();
  } else {
    auto& inst=chipnomadState->project.instruments[cInstrument];
    char error[128];
    if (inst.type!=InstrumentType::Sample) return false;
    auto view=inst.chip.sample;
    if (action==8 && !touch::wavRegion(view)) {
      screenMessage(MESSAGE_TIME_ERROR,"Set forward trim points first");
      return true;
    }
    if (sampleSaveWav16(&view,path.c_str(),error,sizeof(error))) return false;
    if (action==7 || action==8) {
      fileExportDocument(path.c_str(),"audio/wav");
      return true;
    }
  }
  screenMessage(MESSAGE_TIME,"Saved %s",name.c_str());
  return true;
}

static bool storageAction(int action,const std::string& value) {
  if (action==1) {
    const int missing=missingProjectAudio(chipnomadState->project);
    if (missing>=0) {
      screenMessage(MESSAGE_TIME_ERROR,"Instr %02d missing audio - Save As",missing);
      return true;
    }
    if (songFile.empty() || !backupSong(songFile) || projectSave(&chipnomadState->project,songFile.c_str())) return false;
    projectModified=0;
    screenMessage(MESSAGE_TIME,"Saved %.18s",appSettings.projectFilename);
  } else if (action==3 || action==4) {
    bool restore=action==4;
    std::string path=restore?songFile+".bak.cct":value;
    if (!readable(path)) return false;
    if (projectLoadFromPath(path.c_str())) return true; // Keep the loader's specific error.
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

// Reuse the same save/backup path for the title and all tracker menus.
static void saveSongNow() {
  if (songFile.empty()) androidStorage(6,appSettings.projectFilename);
  else if (!storageAction(1,{})) screenMessage(MESSAGE_TIME_ERROR,"Save failed - try Save As");
}
