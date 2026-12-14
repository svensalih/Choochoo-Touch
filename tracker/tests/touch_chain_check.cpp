#include "touch_chain.h"
#include <algorithm>
#include <cassert>
#include <cstdio>

namespace touch {
static Project project;
struct State { Project& project; } state{project};
auto chipnomadState=&state;
static ChainCopy chainCopy;
enum class Dock {closed};
Dock tools;
int editRow,editTrack,editRef,songTop,chainTop,chainField,projectModified;
int songRow,songTrack,chainRow;
int *pSongRow=&songRow,*pSongTrack=&songTrack,*pChainRow=&chainRow;
int chainId() { return project.song[songRow][songTrack]; }
void touchSelectSong(int r,int t) { songRow=r; songTrack=t; }
struct Screen { void fullRedraw() {} } screen;
auto currentScreen=&screen;
int slot=8, published=0;
int findEmptyPatternForTrack(Project*,int) { return slot; }
int findEmptyChainForTrack(Project*,int) { return slot; }
enum class EditObject {song,pattern,chain};
struct EditHistoryScope { explicit EditHistoryScope(const char*) {} };
template<typename... Args> bool editHistoryCapture(Args...) { return true; }
void appPublishProjectEdit() { ++published; }
void press(int) {}
enum {MESSAGE_TIME,MESSAGE_TIME_ERROR};
void screenMessage(int,const char*) {}
#include "touch_chain.inc"

void act(int row,int action) {
  songRow=editRow=row;
  editRef=chainId();
  chainAction(action);
}
void check() {
  auto& p=project;
  p.pitchTable.octaveSize=12;
  p.pitchTable.length=96;
  assert(sampleRoot(p.pitchTable)==48);
  p.pitchTable.octaveSize=19;
  assert(sampleRoot(p.pitchTable)==76);
  p.pitchTable.length=76;
  assert(sampleRoot(p.pitchTable)==0);
  p.tracksCount=2;
  for (auto& row:p.song) row[0]=EMPTY_VALUE_16;
  p.song[0][0]=4;
  p.song[1][0]=5;
  p.chains[4].rows[15]={33,254};
  act(0,0);
  p.chains[4].rows[15].transpose=7;
  act(1,1);
  assert(!published && p.song[1][0]==5);
  act(7,1);
  assert(p.song[7][0]==8 && p.chains[8].rows[15].transpose==254);
  slot=9;
  act(0,2);
  assert(songRow==2 && p.song[2][0]==9 && p.song[0][0]==4);
  assert(p.chains[9].rows[15].phrase==33 && p.chains[9].rows[15].transpose==7);
  p.chains[9].rows[15].phrase=12;
  assert(p.chains[4].rows[15].phrase==33);
  slot=EMPTY_VALUE_16;
  act(0,2);
  assert(published==2 && p.song[3][0]==EMPTY_VALUE_16);
  p.viewMode=ViewMode::simplified;
  slot=10;
  act(3,1);
  assert(published==2);
  p.patterns[4].length=3;
  p.patterns[4].bars[2]={44,11};
  act(0,2);
  assert(published==3 && p.patterns[10].length==3 && p.patterns[10].bars[2].phrase==44);
  assert(p.patterns[10].bars[2].transpose==11);
}
}
int main() { touch::check(); puts("Chain actions and sample root passed"); }
