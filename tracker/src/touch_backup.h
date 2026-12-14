#pragma once
#include <cstdio>
#include <string>

static bool readable(const std::string& path) {
  FILE* f=fopen(path.c_str(),"rb");
  if (!f) return false;
  fclose(f);
  return true;
}

static bool backupSong(const std::string& songFile) {
  std::string backup=songFile+".bak.cct", tmp=backup+".tmp";
  FILE* in=fopen(songFile.c_str(),"rb");
  if (!in) return false;
  FILE* out=fopen(tmp.c_str(),"wb");
  if (!out) { fclose(in); return false; }
  char buf[16384];
  size_t n;
  while ((n=fread(buf,1,sizeof(buf),in)) && fwrite(buf,1,n,out)==n) {}
  bool ok=!n && !ferror(in);
  fclose(in);
  if (fclose(out) || !ok || rename(tmp.c_str(),backup.c_str())) {
    remove(tmp.c_str());
    return false;
  }
  return true;
}
