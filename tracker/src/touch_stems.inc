// The worker owns its input. It never writes into an open project.
static std::future<bool> stems;
static void splitStems(const InstrumentSample& s) {
  if (stems.valid()) { screenMessage(MESSAGE_TIME,"Splitting stems..."); return; }
  int start=sampleMarkerToStartFrame(s.frameCount,s.start);
  int frames=int(sampleMarkerToEndFrame(s.frameCount,s.end))-start;
  int channels=s.channels,rate=s.sampleRate;
  if (!s.data || channels<1 || channels>2 || rate<1 || frames<1 || frames>2880000) {
    screenMessage(MESSAGE_TIME_ERROR,"Trim to 2.88M frames max"); return;
  }
  char root[PATH_LENGTH+1],folder[PATH_LENGTH+1];
  if (fileGetDefaultDirectory(root,sizeof(root)) ||
      snprintf(folder,sizeof(folder),"%s/samples/Stems",root)>=int(sizeof(folder)) ||
      fileCreateDirectoryRecursive(folder)) {
    screenMessage(MESSAGE_TIME_ERROR,"Cannot open Stems"); return;
  }
  std::vector<int16_t> input(s.data+start*channels,s.data+(start+frames)*channels);
  stems=std::async(std::launch::async,[input=std::move(input),frames,channels,rate,dir=std::string(folder)] {
    StemSplit result(input.data(),frames,channels,rate);
    InstrumentSample sample{};
    sample.frameCount=frames; sample.channels=channels; sample.sampleRate=rate;
    const char* names[]={"Drums","Bass","Vocals","Other"};
    std::string files[4];
    for (int n=1;n<=9999;n++) {
      bool used=false;
      for (int i=0;i<4;i++) {
        files[i]=dir+"/"+std::to_string(n)+"_"+names[i]+".wav";
        if (FILE* f=fopen(files[i].c_str(),"rb")) { fclose(f); used=true; break; }
      }
      if (used) continue;
      for (int i=0;i<4;i++) {
        sample.data=result.pcm[i].data();
        char error[128];
        if (sampleSaveWav16(&sample,files[i].c_str(),error,sizeof(error))) {
          while (i) std::remove(files[--i].c_str());
          return false;
        }
      }
      return true;
    }
    return false;
  });
  screenMessage(MESSAGE_TIME,"Splitting stems...");
}
