#include "touch_backup.h"
#include <cassert>
#include <fstream>
#include <filesystem>

int main(int argc,char** argv) {
  assert(argc==2);
  std::string song=std::string(argv[1])+"/test.cct";
  std::string previous=song+".bak.cct";
  assert(!backupSong(song));
  std::string original(32769,'a');
  original[3]=0;
  std::ofstream(song,std::ios::binary)<<original;
  assert(backupSong(song) && readable(previous));
  std::ofstream(song)<<"new";
  auto read=[](const std::string& file) {
    std::ifstream in(file,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  assert(read(previous)==original);
  std::filesystem::create_directory(previous+".tmp");
  assert(!backupSong(song));
  assert(read(previous)==original && read(song)=="new");
  std::filesystem::remove(previous+".tmp");
  assert(backupSong(song) && read(previous)=="new");
  puts("Project backup checks passed");
}
