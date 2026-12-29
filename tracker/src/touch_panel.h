#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>

namespace touch {
// Android's monospaced panel. Hit testing on a text label needs the same
// glyph advance as the renderer, including on short screens.
inline int panelAdvance(int width,int boxW,int boxH,int n,bool left=false,bool compact=false) {
  return std::max(1,std::min({width/26,(boxW-width/(left ? 12:55))/n,boxH/(compact ? 2:3)}));
}
constexpr int rows = 7;
constexpr int columns(int row) { return row == 0 ? 5 : 4; }
struct Layout {
  int width, height;
  int top() const { return std::min(width * 3 / 4, height * 45 / 100); }
  int bottom() const { return height - height / 40; }
  int y(int row) const { return top() + (bottom() - top()) * row / rows; }
  int x(int row, int column) const { return width * column / columns(row); }
  int hit(int px, int py) const {
    if (px < 0 || px >= width || py < top() || py >= bottom()) return -1;
    int r = 0, c = 0;
    while (r + 1 < rows && py >= y(r + 1)) ++r;
    while (c + 1 < columns(r) && px >= x(r, c + 1)) ++c;
    return r * 5 + c;
  }
};
// The start screen uses window pixels. Drawing and input share the same rows.
struct TitleLayout {
  int width,height;
  bool resume;
  int choices() const { return resume ? 4:3; }
  int rowHeight() const { return std::max(1,std::min(height/10,width/5)); }
  int logoWidth() const { return std::min(width*4/5,height*4/5); }
  int logoHeight() const { return logoWidth()*36/215; }
  int top() const { return (height-logoHeight()-(choices()+2)*rowHeight())/2; }
  int menu() const { return top()+logoHeight()+2*rowHeight(); }
  int action(int row) const {
    // Existing command ids for Resume, New, Open and Recent.
    constexpr int ids[]={10,12,11,13};
    return ids[row+(resume ? 0:1)];
  }
  int hit(int x,int y) const {
    if (x<0 || x>=width || y<menu() || y>=menu()+choices()*rowHeight()) return 99;
    return action((y-menu())/rowHeight());
  }
};
bool titleOpen();
constexpr int panel = 0x30251a;
constexpr int amber = 0xffb54d;
constexpr int bright = 0xffd28b;
constexpr int background = 0x15110b;
constexpr int line = 0x91632d;
const char* label(int id);
bool selected(int id);
void press(int id);
}

namespace touch {
enum class Page { detail, song, phrase, sampler, instruments, mixer, inputs, chain, types, slots, sources, sound, fxPick, fxList, fxValue, batch, arrange, sampleInfo };
inline int effectColumns=0;
enum class SoundGroup { basic, envelope, filter, stretch, age, replace, root };
inline bool rootShortcut=false;
inline bool musicRow=false,musicPad=false,beatMarkerOpen=false;
constexpr int beatWaveTop=2,beatWaveBottom=12;
inline bool rootKeyView=false,rootTempoView=false;
inline SoundGroup soundGroup=SoundGroup::basic;
constexpr int ageTypeAt(int r,int c) {
  return r>=3 && r<=4 && c>=0 && c<2 ? (r-3)*2+c:-1;
}
enum class Dock { closed, numeric, piano, chops, chopNumber, menu, step, chains, tracks, selection, songRows, rest, length, cycle, stepEdit, stepPad };
constexpr int stepFirstRail=7;
constexpr bool editingSteps(Dock d) { return d==Dock::stepEdit || d==Dock::stepPad; }
int noteShift(int row);
int stepThumb(int field);
constexpr bool lengthPanel(Dock d) { return d==Dock::length || d==Dock::cycle; }
constexpr int restChoice(int row,int col) {
  return row>=3 && row<=10 && col>=0 && col<2 ? (row-3)*2+col+1:0;
}
constexpr bool notePicker(Dock d) { return d==Dock::piano || d==Dock::chops; }
inline int chopPickerCount=0;
// Sample has one dedicated Record/Stop take control below the waveform.
constexpr int transportKey(Page page,int c) { return page==Page::sampler && c>=2 ? c+1:c; }
constexpr int chopColumns(int count) { return count<=4 ? 2:count<=8 ? 4:6; }
constexpr int chopIndex(int page,int row,int column,int count) {
  return page*12+(row-11)*chopColumns(count)+column;
}
constexpr int chopDigit(int row,int column) { return ((row-11)*5+column+1)%10; }
inline bool tracker(Page v) { return v==Page::song || v==Page::chain || v==Page::phrase; }
constexpr Page tabPages[]={Page::song,Page::chain,Page::phrase,Page::sampler,Page::instruments,Page::mixer};
constexpr const char* tabNames[]={"Song","Chain","Phrase","Sample","Instr","Mixer"};
inline bool hasTabs(Page v) { return tracker(v) || v==Page::arrange || v==Page::sound || v==Page::sampler || v==Page::instruments || v==Page::mixer || v==Page::inputs; }
Dock dock();
int phraseTop();
// Chain and the note/chop pickers have only a column header below the tabs.
constexpr int gridFirst(Page v,Dock d) {
  return v==Page::chain || (v==Page::phrase && notePicker(d)) ? 2:3;
}
constexpr int phraseStep(int top,int row,Dock d) {
  return top+row-gridFirst(Page::phrase,d);
}
constexpr int beatColors[]={0x412b15,0x1b262f,0x39212c,0x1a3026};
constexpr int beatColor(int step) { return beatColors[(step/4)%4]; }
constexpr bool startsBeat(int step) { return step%4==0; }
Page page();
inline bool inputsChanged=true;
inline bool trackFXOpen=false;
inline bool interactionOpen=false;
constexpr int trackFXInset(int width) { return width/20; }
// A single snapshot from Android's layout thread. Window pixels, like SDL
// finger events. Use proportional defaults before the first layout pass.
inline std::atomic<uint32_t> waveMetrics{0};
struct WaveArea {
  int left=0,width=0,grip=0;
};
inline WaveArea waveArea(int width) {
  const auto metrics=waveMetrics.load();
  const int margin=std::min(width/5,metrics ? int(metrics>>16):width*7/100);
  const int grip=metrics ? int(metrics&65535):width*12/100;
  return {margin,std::max(1,width-2*margin),std::clamp(grip,1,std::max(1,width/4))};
}
struct CutGraphData {
  const int16_t* pcm=nullptr;
  int channels=0;
  uint32_t first=0,last=0,left=0,right=0,heard=0,end=0;
  uint32_t boundaries[128]{},count=0;
  uint32_t beatOne=UINT32_MAX,cursor=UINT32_MAX;
};
CutGraphData cutGraph();
CutGraphData beatMarkerGraph();
struct WaveHandles {
  int start=-1,end=-1,loop=-1,active=-1;
};
WaveHandles waveHandles(int width);
void resetSampleTools();
inline bool processOpen=false, chopOpen=false, wideWave=false, sampleActions=false;
inline Page volumePad=Page::detail;
inline bool thresholdOpen=false, beatChopOpen=false;
inline bool chopHome=false, harmonyOpen=false, harmonyGrid=false;
inline Page tempoPage=Page::detail;
inline bool trimOpen=false, manualOpen=false, returnToPhrase=false;
inline int sampleReturnRow() { return sampleActions ? 12:13; }
inline int waveBottom() {
  if (tempoPage==Page::sampler) return 10;
  if (!chopOpen) return returnToPhrase ? sampleReturnRow():sampleActions ? 13:14;
  if (harmonyOpen) return harmonyGrid ? 12:13;
  if (manualOpen) return 13;
  return trimOpen ? 14:wideWave ? 12:10;
}
inline bool tempoFooter(Page v) { return tracker(v) || v==Page::instruments || v==Page::sound; }
inline bool tempoCell(Page v,int r,int c) {
  return tempoFooter(v) ? r==14 && c==(v==Page::instruments ? 2:3) :
    (v==Page::mixer || v==Page::sampler || v==Page::inputs) && r==1 && transportKey(v,c)==4;
}
inline bool tappingTempo=false;

inline bool tempoPad(Page v,int r) { return v!=Page::detail && v==tempoPage && r>=11 && r<=13; }
enum class Contact { down, motion, up };
void cancelVolumeGesture();
bool volumeContact(Contact event,int64_t finger,int x,int y,int width,int height);
bool directContact(Contact event,int64_t finger,int x,int y,int width,int height,unsigned now);
void directCancel();
void directTick(unsigned now);
enum class SuggestView { local, pick, linked, pattern, euclidean, accent, groove, human };
enum class PatternPad { none, hits, shift, amount };
inline PatternPad patternPad=PatternPad::none;
inline SuggestView suggestView=SuggestView::local;
inline bool suggestMenu=false,humanMenu=false,driftMenu=false,evolveMenu=false,followMenu=false;
// Stable control IDs used by the batch editor. Only the screen rows move.
// Drawing, hit testing and gestures share this SDL-thread snapshot.
struct EvolvePanel {
  enum Action {
    Title=0, Start, Pitch, Velocity, Timing, Activity, Direction, Duration,
    Recovery, Progress, Order, Save, Switches, Apply, Transport,
    Add, Help, Info, Memory, Healing, Motion, Accent, TimePattern, TimePattern2, TimeSide, TimeUnit, Division,
    PitchPattern, PitchPattern2, PitchKey, KeyBack, KeyScope, Inherit, RootA, RootB,
    ScalesA, ScalesB, ScalesC, CustomLabel, CustomA, CustomB, CopiedKey, SourceKey, KeyHint,
    CutBack, CutScope, CutType, CutSensitivity, CutGraph, CutEdges, CutUnit, CutMotion, CutMotion2, CutStatus,
    CutBeat, CutTempo, CutGridA, CutGridB, CutAnchor, CutRatio, CutBeatInfo, CutListen, CutDone, CutValue, CutKeys1, CutKeys2, CutKeys3, CutKeys4, CutEnter,
    ActivityDirection, FillSource, ScaleBack, ScaleRange, ScaleMotion, ActivityModes, Ghost, GhostLow, GhostHigh,
    RhythmBack, RhythmMode, Rotation, RhythmResult,
    Mutation, MutationBack, MutationAmount, MutationEvery, MutationReturn, MutationHint, Protect, ProtectBack, ProtectHint, ProtectRange, ProtectDone,
    ProtectGrid, ProtectLast=ProtectGrid+7,
    Print, PrintBack, PrintHeader, PrintBars, PrintStatus, PrintSource, PrintLength, PrintUse, PrintStop,
    StepsBack, StepsHead, StepsFirst, StepsLast=StepsFirst+8, StepsRange, StepsWhy, StepsLevel, StepsPlay,
    Pick // Pick + parameter ID
  };
  static constexpr int capacity=15;
  int actions[capacity]{},size=0,detail=0;
  bool picking=false,classic=false,keyOpen=false;
  bool accent=false,contrast=false;
  bool printing=false;
  bool applied=false;
  int printBars=0,printStatus=0;
  bool printArmed=false,printStarted=false;
  bool cutOpen=false,cutHit=false;
  bool protectOpen=false,mutationOpen=false,scaleOpen=false;
  bool rhythmOpen=false;
  bool stepsLink=false,stepsOpen=false;
  int stepsTop=0,stepsSelected=-1,stepsCount=0,stepsVisible=0;
  int stepsLimit() const { return std::max(0,stepsCount-stepsVisible); }
  int stepsRow(int id) const { return stepsTop+id-StepsFirst; }
  int listedStep(int r) const {
    const int id=action(r);
    return stepsOpen && id>=StepsFirst && id<=StepsLast ? stepsRow(id):-1;
  }
  int protectTop=0,protectSteps=0;
  int protectLimit() const { return std::max(0,(protectSteps+3)/4-8); }
  int protectRow(int id,int c) const { return 4*(protectTop+id-ProtectGrid)+c; }
  int cutField=0,cutUnits=0;
  void append(int action) {
    if (size<capacity) actions[size++]=action;
  }
  int action(int row) const { return row>=0 && row<size ? actions[row]:-1; }
  int rowFor(int id) const {
    for (int i=0;i<size;++i) if (actions[i]==id) return i;
    return -1;
  }
  bool removable() const { return (detail>=Start && detail<=Activity) || detail==Memory; }
  int columns(int row) const {
    if (action(row)>=ProtectGrid && action(row)<=ProtectLast) return 4;
    if (action(row)>=StepsHead && action(row)<=StepsLast) return 3;
    switch (action(row)) {
    case Progress: return stepsLink ? 2:1;
    case StepsPlay: return 2;
    case ProtectRange: return 3;
    case ActivityDirection: return 3;
    case PrintBars: case FillSource: case ScaleRange: case ScaleMotion: return 4;
    case ProtectDone: case MutationBack: case Ghost: case RhythmMode: return 2;
    case ActivityModes: return 4;
    case -1: return 0;
    case CutScope: case CutMotion: case CutKeys1: case CutKeys2: case CutKeys3: case CutKeys4: return 3;
    case CutMotion2: return cutHit?3:2;
    case CutType: case CutRatio: case CutGridA: case CutGridB: return 3;
    case CutDone: case CutBeat: case CutBack: case CutEdges: case CutEnter: return 2;
    case CutUnit: return cutUnits;
    case Motion: return classic ? 4:3;
    case Accent: return accent ? 3:1;
    case RootA: case RootB: case CustomA: case CustomB: return 6;
    case KeyScope: case ScalesC: return 2;
    case ScalesA: case ScalesB: case PitchPattern: case PitchPattern2:
    case TimePattern: case TimeSide: return 3;
    case TimePattern2: return classic ? 3:2;
    case TimeUnit: return 2;
    case Division: return 6;
    case Direction: return 4;
    case Transport: return 3;
    case Order: case Switches: return 2;
    case Help: return removable() ? 2:1;
    default: return 1;
    }
  }
};
inline EvolvePanel evolvePanel;
// -1 for Free/Pendulum, otherwise the selected directed Drift mode.
inline int driftLayout=-1;
inline bool eqMenu=false;
// SDL-thread snapshot. The low half of Android's metrics is 48 dp in pixels.
// Allow half a dp of rounding so 800 dp keeps the familiar nine Phrase steps.
inline int foldedRows=0;
inline int fillListRows=8;
inline void layoutFillList(EvolvePanel& v) {
  v.size=0;
  v.stepsVisible=std::min(v.stepsCount,fillListRows);
  v.stepsTop=std::clamp(v.stepsTop,0,v.stepsLimit());
  v.append(EvolvePanel::StepsBack);
  v.append(EvolvePanel::StepsHead);
  for (int i=0;i<v.stepsVisible;++i) v.append(EvolvePanel::StepsFirst+i);
  v.append(EvolvePanel::StepsRange);
  v.append(EvolvePanel::StepsWhy);
  v.append(EvolvePanel::StepsLevel);
  v.append(EvolvePanel::StepsPlay);
}
inline int rowsToFold(int height,int target) {
  if (target<=0 || height<=0) return 0;
  const int fit=(height-height/20)*96/(target*95);
  return std::clamp(16-fit,0,3);
}
inline bool updateGridSize(int height) {
  const int target=int(waveMetrics.load()&65535);
  const int next=rowsToFold(height,target);
  const int rows=target>0 ? std::clamp((height-height/20)/target-6,3,9):8;
  const bool resize=fillListRows!=rows && evolveMenu && evolvePanel.stepsOpen;
  fillListRows=rows;
  if (resize) layoutFillList(evolvePanel);
  if (next==foldedRows && !resize) return false;
  foldedRows=next;
  return true;
}
constexpr int defaultRows(Page v) { return v==Page::phrase ? 9:v==Page::chain ? 12:11; }
inline int closedRows(Page v) { return defaultRows(v)-foldedRows; }
// Keep tool and transport IDs stable. Only the last grid rows collapse.
inline int gridFooter(Page v,Dock d) {
  if (editingSteps(d)) return stepFirstRail;
  if (lengthPanel(d)) return 7;
  if (tempoPad(v,11)) return 11;
  if (d==Dock::closed || (v==Page::phrase && d==Dock::selection))
    return gridFirst(v,d)+defaultRows(v);
  return 11;
}
// Keep at least three rows reachable on short phones. The two rows of
// navigation tabs are unavailable during a draft, so reclaim those first.
inline bool compactSteps(Page v,Dock d) { return v==Page::phrase && editingSteps(d) && foldedRows>=2; }
inline int gridEnd(Page v,Dock d) {
  return gridFooter(v,d)-(tracker(v) ? foldedRows:0)+(compactSteps(v,d) ? 2:0);
}
inline bool folded(Page v,Dock d,int row) {
  return (!row && compactSteps(v,d)) || (tracker(v) && row>=gridEnd(v,d) && row<gridFooter(v,d));
}
inline int visibleRows(Page v,Dock d) { return gridEnd(v,d)-gridFirst(v,d); }
inline bool gridRow(Page v,Dock d,int row) {
  return tracker(v) && row>=gridFirst(v,d) && row<gridEnd(v,d);
}
inline int trackStart(Page v) { return v==Page::phrase ? 12:11; }
inline int activeSteps=16;
inline int phraseOffset(int top,Dock d) {
  return std::clamp(top,0,std::max(0,activeSteps-visibleRows(Page::phrase,d)));
}
inline bool trackRow(Page v,Dock d,int row) {
  const int first=trackStart(v);
  return ((v==Page::phrase && d==Dock::closed) || (v==Page::chain && d==Dock::tracks)) &&
         !tempoPad(v,11) && row>=first && row<first+2;
}
inline int trackAt(Page v,int r,int c) { return (r-trackStart(v))*4+c; }
inline int scrollPixels=0;
inline bool scrollGrid(Page v,Dock d,int id) {
  if (id<100) return false;
  int row=(id-100)/8;
  if (v==Page::arrange) return d!=Dock::rest && row>=3 && row<=12;
  if (v==Page::song && row==2 && d==Dock::closed) return true;
  // Dragging a Phrase row number selects steps, even on the last visible row.
  return gridRow(v,d,row) && (v!=Page::phrase || (id-100)%8!=0);
}
// Render the neighbouring bank only while sliding. Column zero stays fixed.
inline int songSlide=0;
inline int songTrack(int bank,int column) {
  return (bank+column-1)%8;
}
inline int adjacentSongTrack(int active,int count,int direction) {
  const int next=(active/4+direction)*4;
  return next<0 || next>=count || !direction ? active:std::min(next+active%4,count-1);
}
void dragSong(int distance,int width);
void swipeTracks(Page v,int direction);
struct RowDrag {
  bool horizontal=false;
  bool lateralMotion(int dx,int dy,int width) {
    if (!active && std::abs(dx)>std::max(8,width/32) && std::abs(dx)>std::abs(dy))
      horizontal=true;
    return horizontal;
  }
  int direction(int dx,int dy,int width) const {
    if (!horizontal || std::abs(dx)<width/6 || std::abs(dx)<=std::abs(dy)) return 0;
    return dx<0 ? 1:-1;
  }
  int anchor=0;
  int change=0;
  bool active=false;
  bool motion(int start,int y,int size,int w) {
    if (!active && std::abs(y-start)<=std::max(6,w/50)) return false;
    active=true;
    int rows=(start-y+(start>y ? size/2:-size/2))/size;
    scrollPixels=y-start+rows*size;
    change=rows-anchor; anchor=rows;
    return true;
  }
};

struct Surface {
  int width, height;
  Page mode;
  Dock tools=Dock::closed;
  static constexpr int count = 15;
  int columnsAt(int r) const {
    if (mode==Page::sampleInfo) {
      if (musicPad) return r>=5 && r<=8 ? 3:r==10 ? 2:1;
      if (beatMarkerOpen) return r>=13 ? 2:1;
      return r==3 || r==10 ? 3:r==6 ? 5:r==8 || r==9 ? 6:r==12 || r==14 ? 2:1;
    }
    if (r==2 && musicRow && mode==Page::sampler) return 2;
    if (r==2 && musicRow && mode==Page::instruments && rootShortcut) return 4;
    if (mode!=Page::detail && volumePad==mode && r>=11 && r<=13) return r==13?3:5;
    if (mode==Page::sampler && r==3 && !chopOpen) return 2;
    if (tempoPad(mode,r)) return r==13 ? 2:tappingTempo ? 1:5;
    if (mode==Page::sampler && chopHome && r==10) return 3;
    if (mode==Page::sampler && harmonyOpen && r==12) return 1;
    if (mode==Page::sampler && (beatChopOpen || harmonyOpen) && r>=13) return 2;
    if (mode==Page::sampler && thresholdOpen && (r==10 || r==11)) return 1;
    if (tempoFooter(mode) && r==14) return mode==Page::instruments ? 3:4;
    if (mode==Page::sampler && !chopOpen && returnToPhrase && r==sampleReturnRow()) return 1;
    if (mode==Page::sampler && chopOpen && !trimOpen && r==13) return 3;
    if (mode==Page::sampler && (!chopOpen || trimOpen) && r>=12)
      return r==12 ? 1:trimOpen ? 2:3;
    if (mode==Page::sampler && chopOpen && r==14) return 3;
    if (mode==Page::batch && suggestMenu) {
      if (r==14) return 3;
      if (suggestView==SuggestView::pick) return 1;
      if (patternPad==PatternPad::amount) return r>=4 && r<=7 ? 3:r>=9 && r<=12 ? 4:1;
      if (patternPad!=PatternPad::none) return (r>=4 && r<=7) || (r>=9 && r<=12) ? 4:1;
      if (r==3 && (suggestView==SuggestView::pattern || suggestView==SuggestView::euclidean)) return 3;
      if (suggestView==SuggestView::human && (r==4 || r==8)) return 2;
      if (suggestView==SuggestView::groove && (r==4 || r==5 || r==7 || r==8)) return r==5 ? 2:3;
      if (suggestView==SuggestView::accent && (r==4 || r==5)) return 3;
      if (suggestView==SuggestView::pattern && (r==4 || r==5)) return 2;
      if (suggestView==SuggestView::euclidean && r==6) return 3;
      if (r==4 && suggestView==SuggestView::linked) return 3;
      return r==7 ? 2:r>=9 && r<=12 ? 4:1;
    }
    if (mode==Page::batch && evolveMenu) return evolvePanel.columns(r);
    if (mode==Page::batch && driftMenu) {
      if (r==1) return 2;
      if (followMenu) return r==14 ? 3 : r==2 || r==3 ? 4:r==6 ? 5:1;
      if (driftLayout>=0) {
        if (r==3) return 3;
        if (r==4) return driftLayout==2 ? 3:2;
        if (r==7 && driftLayout==1) return 4;
      }
      return r==14 ? 3 : r==2 || r==9 ? 4 : r==3 ? 2:1;
    }
    if (mode==Page::batch && eqMenu) return r>=1 && r<=9 ? 1:r==11 ? 2:3;
    if (mode==Page::batch) return r==0 || r==1 || r==13 || (humanMenu && r>=7 && r<=11) ? 1:3;
    if (!r && hasTabs(mode)) return compactSteps(mode,tools) ? 0:6;
    if (mode==Page::arrange && tools==Dock::rest) return restChoice(r,0) ? 2:1;
    if (mode==Page::arrange) return r==2 || r==14 ? 3:1;
    if (mode==Page::fxList && r>=2 && r<=11) return 2;
    if (mode==Page::fxList || mode==Page::fxPick || mode==Page::fxValue) {
      if (r==14 || (mode==Page::fxValue && r>=5 && r<=8)) return 3;
      return r==12?2:1;
    }
    if (mode==Page::phrase && lengthPanel(tools) && r>=7 && r<=13) {
      if (r==7) return 1;
      if (r<=9) return tools==Dock::length ? 3 : (r==8 ? 1:6);
      return r<=11 ? 5:r==12 ? 2:3;
    }
    if (mode==Page::phrase && editingSteps(tools) && r>=stepFirstRail && r<14) {
      if (tools==Dock::stepPad) return r==13 ? 2:r==12 || r<9 ? 4:3;
      return 3;
    }
    if (mode==Page::phrase && tools==Dock::selection && r==13) return 4;
    if (mode==Page::phrase && tools==Dock::menu && r>=11 && r<=13) return 5;
    if (tracker(mode)) {
      if (gridRow(mode,tools,r) || r==gridFirst(mode,tools)-1) return mode==Page::song ? 5:mode==Page::chain ? 3:4+effectColumns;
      if (mode==Page::phrase && r==1 && tools==Dock::selection) return 3;
      if (mode==Page::phrase && r==1 && tools==Dock::menu) return 2;
      if (mode==Page::phrase && r==1 && tools==Dock::step) return 3;
      if (trackRow(mode,tools,r)) return 4;
      if (r==14) return 3;
      if (r==1 && mode==Page::song && tools==Dock::closed) return 3;
      if (r==1) return 1;
      if (mode==Page::chain && tools==Dock::chains && r==13) return 2;
      if (mode==Page::phrase && tools==Dock::step && r==13) return 4;
      if (r>=11 && r<=12) {
        if (tools==Dock::selection || tools==Dock::step || tools==Dock::chains || tools==Dock::songRows) return 3;
        if (tools==Dock::chops) return chopColumns(chopPickerCount);
        if (tools==Dock::chopNumber) return 5;
        if (tools==Dock::piano) return r==11 ? 5:7;
        if (tools==Dock::menu) return 4;
        return r==11 ? 5:3;
      }
      if (r==13) return (tools==Dock::menu || tools==Dock::chops) ? 4:3;
      return mode==Page::song ? 5:mode==Page::chain ? 3:4+effectColumns;
    }
    if (mode==Page::slots) return r==1 ? 3:r==2 ? 2:1;
    if (mode==Page::types || mode==Page::sources) return 1;
    if (mode==Page::instruments && rootShortcut && r==2) return 3;
    if (mode==Page::sound && soundGroup==SoundGroup::root) {
      if (rootTempoView) return r==6 ? 3:r==8 ? 5:r==12 ? 2:1;
      if (rootKeyView) return r==12 ? 2:1;
      if (r==7 || r==8) return 6;
      if (r==10 || r==11) return r==10 ? 5:4;
      return r==12 ? 2:1;
    }
    if (mode==Page::sound && soundGroup==SoundGroup::age) {
      if (r==2) return 3;
      if (ageTypeAt(r,0)>=0) return 2;
    }
    if (mode==Page::sound) return r==10 || r==11 ? 2:r>=13 ? 3:1;
    if (mode==Page::instruments) return r==2 ? 2:r<2 || r>=13 ? 3:1;
    if (mode==Page::sampler && r==1) return 4;
    if (r < 2) return 5;
    if (mode==Page::mixer && trackFXOpen && interactionOpen)
      return r==3 || r==4 ? 4:r==6 || r==14 ? 2:1;
    if (mode==Page::mixer && trackFXOpen && r>=4)
      return r==4 || r==13 ? 2:r==14 ? 3:1;
    if (mode==Page::mixer) return 4;
    if (mode==Page::sampler && r==3 && processOpen) return 2;
    if (mode==Page::sampler && r>=10 && r<=12) return 2;
    if (r >= 11) return 4;
    return r == 2 ? 1 : mode == Page::sampler ? 1 : 2;
  }
  int x(int r,int c) const {
    if (mode==Page::batch && suggestMenu) {
      if (r==3 && c==1 && columnsAt(r)==2) return width*3/5;
      return width*c/columnsAt(r);
    }
    if (mode==Page::batch && evolveMenu) {
      const int id=evolvePanel.action(r);
      if (id==EvolvePanel::Progress && evolvePanel.stepsLink && c==1) return width*7/10;
      if (id>=EvolvePanel::StepsHead && id<=EvolvePanel::StepsLast)
        return c==1 ? width/4:c==2 ? width*3/4:c ? width:0;
      if (evolvePanel.action(r)==EvolvePanel::Help && evolvePanel.removable() && c==1) return width*7/10;
      return width*c/std::max(1,evolvePanel.columns(r));
    }
    if ((mode!=Page::detail && mode==volumePad && r>=11 && r<=13) || tempoPad(mode,r)) return width*c/columnsAt(r);
    if (mode==Page::sampler && r==2 && musicRow && c==1) return width*2/5;
    if (mode==Page::chain && tools==Dock::chains && r==13 && c==1) return width*2/3;
    if (mode==Page::phrase && tools==Dock::stepEdit && r>=stepFirstRail && r<=12)
      return width*(c==0 ? 0:c==1 ? 26:c==2 ? 68:100)/100;
    if (mode==Page::phrase && tools==Dock::step && r==13) {
      constexpr int units[]={0,3,10,13,20};
      return width*units[c]/20;
    }
    if (mode==Page::sampler && r==14 && !chopOpen && (c==1 || c==2))
      return c==1 ? width*3/10:width*7/10;
    if (r==1 && mode==Page::song && tools==Dock::closed && (c==1 || c==2)) return c==1 ? width/2:width*3/4;
    if (r==1 && mode==Page::phrase && tools==Dock::selection && (c==1 || c==2))
      return width*(c==1 ? 46:66)/100;
    if (r==1 && mode==Page::phrase && tools==Dock::menu && c==1) return width*2/3;
    if (mode==Page::batch && eqMenu) {
      if (r==12 && (c==1 || c==2)) return c==1 ? width/6:width-width/6;
      return width*c/columnsAt(r);
    }
    if (mode==Page::batch && driftMenu && columnsAt(r)==3 && r!=14) {
      if (r==3 && (c==1 || c==2)) return width*(c==1 ? 32:58)/100;
      return width*c/3;
    }
    if (mode==Page::batch && columnsAt(r)==3 && r>=2 && r<=11 && (c==1 || c==2)) return c==1?width/6:width-width/6;
    if (mode==Page::fxList && r>=2 && r<=11 && c==1) return width/4;
    if (mode==Page::sound && r==13 && soundGroup!=SoundGroup::age && columnsAt(r)==3 && (c==1 || c==2)) return c==1?width/6:width-width/6;
    if ((mode==Page::instruments || mode==Page::slots) && r==1 && (c==1 || c==2))
      return c==1 ? width/6:width-width/6;
    return width*c/columnsAt(r);
  }
  int y(int r) const {
    if (mode==Page::batch && evolveMenu) {
      static_assert(count>=EvolvePanel::capacity);
      const int n=std::max(1,evolvePanel.size);
      return height/40+(height-height/20)*std::min(r,n)/n;
    }
    if (compactSteps(mode,tools)) {
      const int hidden=foldedRows-2;
      const int logical=std::max(0,r-1)-std::clamp(r-gridEnd(mode,tools),0,hidden);
      return height/40+(height-height/20)*logical/(count-1-hidden);
    }
    const int hidden=tracker(mode) ? foldedRows:0;
    const int logical=r-std::clamp(r-gridEnd(mode,tools),0,hidden);
    const int extra=hasTabs(mode) ? 1:0;
    return height/40+(height-height/20)*(logical+(r ? extra:0))/(count+extra-hidden);
  }
  struct Rect { int left,top,right,bottom; };
  Rect bounds(int r,int c) const {
    if (!r && hasTabs(mode)) {
      int mid=(y(0)+y(1))/2;
      return {width*(c%3)/3,c<3 ? y(0):mid,width*(c%3+1)/3,c<3 ? mid:y(1)};
    }
    return {x(r,c),y(r),x(r,c+1),y(r+1)};
  }
  int hit(int px,int py) const {
    if (px<0 || px>=width || py<y(0) || py>=y(count)) return -1;
    int r=0,c=0;
    while (r+1<count && py>=y(r+1)) ++r;
    if (!r && hasTabs(mode)) {
      for (int i=0;i<6;++i) {
        auto b=bounds(r,i);
        if (px>=b.left && px<b.right && py>=b.top && py<b.bottom) return 100+i;
      }
      return -1;
    }
    while (c+1<columnsAt(r) && px>=x(r,c+1)) ++c;
    return 100+r*8+c;
  }
};
const char* cell(int row,int col);
bool focus(int row,int col);
void activate(int row,int col);
void scroll(int delta);
bool beginGrid(int id,int x,int y,int width,int height);
bool moveGrid(int x,int y,int width,int height,unsigned now,bool release);
void tickGrid(unsigned now);
void cancelGrid();
void openStepInstruments(int row,bool fromNote=false);
int cableTarget(int id);
int gestureTarget(int id);
bool finishBeforeNextTap(int target);
bool deliverOnRelease(int id,int target);
void specialTap(int id,int target,int count);
inline bool songNameTarget(Page view,Dock dock,int id) {
  return view==Page::song && dock==Dock::closed && id>=100 && (id-100)/8==2 &&
         (id-100)%8>=1 && (id-100)%8<=4;
}
void markSong(int id);
void openPhraseActions(int id);
void startCable(int target);
void finishCable();
void releaseQuickTake();
// A fired hold owns finger-up even when it opens a different page. Only
// a pending tap can turn into a drag or be cancelled by a different hit.
constexpr int releaseMotion(int moved,int start,int hit,bool adjusted) {
  return moved ? moved : int(adjusted || start!=hit);
}
void importSlot(int target);
struct TapPair {
  int id=-1,target=-1;
  Page page=Page::detail;
  unsigned time=0;
  bool delivered=false;
  bool matches(int cell,int slot,Page view,unsigned now) const {
    return target>=0 && id==cell && target==slot && page==view && now-time<270u;
  }
};
struct InstrumentHold {
  unsigned started=0;
  bool pending=false;
  void begin(Page page,int id,unsigned now,Dock d=Dock::closed) {
    started=now;
    pending=songNameTarget(page,d,id) ||
      (page==Page::song && d==Dock::closed && id>=100 && (id-100)%8==0 && gridRow(page,d,(id-100)/8)) ||
      (page==Page::phrase && !editingSteps(d) && d!=Dock::selection && gridRow(page,d,(id-100)/8) && (id-100)%8==2);
  }
  void motion(int dx,int dy,int width) {
    int radius=std::max(8,width/32);
    if (dx>radius || dx< -radius || dy>radius || dy< -radius) pending=false;
  }
  bool fire(unsigned now) {
    if (!pending || now-started<450u) return false;
    pending=false;
    return true;
  }
};
constexpr int pianoKey(int r,int c) {
  constexpr int black[]={1,3,6,8,10}, white[]={0,2,4,5,7,9,11};
  const int n=r==11 ? black[c]:white[c];
  return 5+n+n/4;
}
constexpr int scale(int pos,int length,int maxValue) {
  return length<=1 ? 0 : (std::clamp(pos,0,length-1)*maxValue+(length-1)/2)/(length-1);
}
// Own the initial type until release. A small motion remains a tap.
// Inset the end points so full range is reachable clear of Android edges.
struct AgeDrag {
  bool active=false;
  int level(int startX,int x,int left,int width,bool finish) {
    const int inset=std::max(4,width/16);
    if (!active && std::abs(x-startX)<std::max(6,width/22)) return -1;
    active=!finish;
    return scale(x-left-inset,width-2*inset,100);
  }
};
void beginEQContact(int id,int x,int y,int w,int h);
bool adjust(int id,int startX,int x,int y,int w,int h,bool finish);
int slider(int r,int c);
int meter(int c,int height);
void pollImport();
}
