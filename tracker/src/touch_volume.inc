// Own instrument volume vertically. Phrase keeps vertical scrolling until
// the user opens a volume cell. A keypad tap never falls through to a note.
static void setLevel(Page v,int value) {
  if (v==Page::phrase) {
    if (editRow!=touchPhraseRow() || *pSongTrack!=editTrack || editRef!=chainId()) return;
    touchEditStep(3,value);
    editRef=chainId();
    appPublishProjectEdit();
  } else if (v==Page::sound) changeSound(3,value);
  else {
    auto& inst=chipnomadState->project.instruments[cInstrument];
    if (volumeShown(inst.volume)==value) return;
    EditHistoryScope edit("Instrument volume");
    if (!editHistoryCaptureModel(cInstrument)) return;
    inst.volume=volumeRaw(value);
    previewDirty=audition;
    projectModified=1;
    appPublishProjectEdit();
  }
  touchInvalidate();
}
static void closeVolume() {
  if (volumePad==Page::phrase) tools=Dock::closed;
  volumePad=Page::detail;
  volumeDigits=-1;
  touchInvalidate();
}
static struct VolumeGesture {
  int64_t owner=0;
  int key=-1,initial=0,origin=0;
  bool dragging=false,padKey=false;
  Page view=Page::detail;
} volumeGesture;
void cancelVolumeGesture() {
  if (volumeGesture.dragging) editHistoryGesture(false);
  volumeGesture={};
  if (volumePad!=Page::detail) closeVolume();
}
bool volumeContact(Contact event,int64_t finger,int x,int y,int w,int h) {
  auto& state=volumeGesture;
  auto& owner=state.owner;
  auto& key=state.key;
  auto& dragging=state.dragging;
  auto& padKey=state.padKey;
  auto& view=state.view;
  auto& initial=state.initial;
  auto& origin=state.origin;
  auto v=page();
  if (event!=Contact::down && key<0) return false;
  if (key>=0 && finger!=owner) return true;
  if (direct.kind!=DirectGesture::idle) return false;
  if (event==Contact::down && volumePad!=Page::detail && volumePad!=v) closeVolume();
  int hit=Surface{w,h,v,tools}.hit(x,y);
  int r=(hit-100)/8,c=(hit-100)%8;
  if (event==Contact::down) {
    if (key>=0) { editHistoryGesture(false); key=-1; }
    if (tempoPage!=Page::detail || hit<100 || v==Page::detail) return false;
    bool instrument=(v==Page::instruments && r==10 &&
      chipnomadState->project.instruments[cInstrument].type!=InstrumentType::none) ||
      (v==Page::sound && r==3 && soundGroup==SoundGroup::basic);
    bool opened=volumePad==v;
    padKey=opened && r>=11 && r<=13;
    bool cell=opened && v==Page::phrase && c==3 && gridRow(v,tools,r) &&
      phraseStep(stepTop,r,tools)==editRow;
    if (!padKey && !instrument && !cell) {
      if (opened) { closeVolume(); return r!=0 && r!=14; }
      return false;
    }
    view=v; owner=finger; key=hit; origin=y; dragging=false;
    if (instrument) {
      if (v==Page::sound) soundRow=3;
      draft=volumeShown(chipnomadState->project.instruments[cInstrument].volume);
    }
    initial=draft;
    return true;
  }
  bool up=event==Contact::up;
  if (v!=view) { editHistoryGesture(false); key=-1; closeVolume(); return true; }
  if (!padKey || key==100+13*8+1) {
    if (abs(y-origin)>std::max(6,w/50)) dragging=true;
    if (dragging) {
      int next=std::clamp(initial+(origin-y)*255/std::max(h,1),0,127);
      if (next!=draft) {
        editHistoryGesture(true);
        draft=next; volumeDigits=-1;
        setLevel(v,draft);
      }
    }
  }
  if (!up) return true;
  int pressed=key;
  key=-1;
  if (dragging) { dragging=false; editHistoryGesture(false); return true; }
  if (pressed!=hit) return true;
  if (!padKey) { volumePad=v; volumeDigits=-1; }
  else if (r<13) {
    int digit=chopDigit(r,c);
    int next=std::max(0,volumeDigits)*10+digit;
    if (next>127) { volumeDigits=-1; screenMessage(MESSAGE_TIME,"Volume 0 - 127"); }
    else draft=volumeDigits=next;
  } else if (c==1) volumeDigits=-1;
  else {
    if (c==2) setLevel(v,draft);
    else if (v==Page::phrase) setLevel(v,EMPTY_VALUE_16);
    closeVolume();
  }
  touchInvalidate();
  return true;
}
