// Suggest is an optional subpage of Autofill. Back returns to the exact
// manual settings without leaving a preview in the mixer.
static int suggestionPage;
static void openSuggestions() {
  auto& p=chipnomadState->project;
  auto& s=batch.suggestion;
  s.begin(p,::touch::readPhrase(p,batchPhrase),batch.mask,batch.instrument,batchPhrase>=0 ? fillTranspose(p):0);
  if (!s.soundCount) { screenMessage(MESSAGE_TIME,"Select an instrument first");return; }
  if (!s.capacity) {
    screenMessage(MESSAGE_TIME,s.start>=s.end ? "Select steps inside Cycle":"No free steps in selection");
    return;
  }
  suggestionPage=s.start/16;
  suggestionRevision=editHistoryRevision();
  batch.op=BatchOp::suggest;
  suggestMenu=true;
  rhythmDirty=batchPhrase>=0;
}
static int suggestionRow(int r,int c) { return suggestionPage*16+(r-9)*4+c; }
static const char* suggestionText(int r,int c) {
  const auto& s=batch.suggestion;
  static char buf[64];
  if (!r) return "< Autofill";
  if (r==1) {
    if (batchPhrase<0) return "New Phrase after Apply";
    snprintf(buf,sizeof(buf),"T%d Ph%d%s%s",batchTrack+1,batchPhrase,
             batch.evolveShared?" Shared":"",s.tailRisk?" Tail risk":"");
    return buf;
  }
  if (r==2) {
    const auto& src=s.sounds[s.sound];
    const auto& p=chipnomadState->project;
    PhraseRow row{};
    row.note=src.note;row.instrument=src.instrument;
    for (auto& fx:row.fx) fx={FX_ID_EMPTY,0};
    if (src.slice>=0) row.fx[0]={fxSLI,uint8_t(src.slice)};
    FillStep hit{};
    stepSound(hit,p,row,batchPhrase<0?0:fillTranspose(p),nullptr);
    snprintf(buf,sizeof(buf),"I%02d  %s  Vol %d%s",src.instrument,hit.sound,src.level,s.soundCount>1?" >":"");
    return buf;
  }
  if (r==3) {
    if (!s.capacity) return "Tap X to free a step";
    snprintf(buf,sizeof(buf),"Add %d of %d",s.amount,s.capacity);
    return buf;
  }
  if (r>=4 && r<=6) {
    const char* names[]={"Even    Spread hits","Push    Before beats","Answer  Echo motif"};
    return s.has(r-4) ? names[r-4]:"";
  }
  if (r==7) return "Original";
  if (r==8) {
    if (s.start/16==(s.end-1)/16) return "+ New   Tap for rest";
    snprintf(buf,sizeof(buf),"%02d-%02d   Next >",suggestionPage*16+1,std::min(s.limit,16*(suggestionPage+1)));
    return buf;
  }
  if (r>=9 && r<=12) {
    const int i=suggestionRow(r,c);
    if (i>=s.limit || !batch.mask.has(i)) return "";
    return number(s.excluded.has(i)?"X%02d":s.added().has(i)?"+%02d":
                  s.written.has(i)?"*%02d":s.available.has(i)?"%02d":"-%02d",i+1);
  }
  if (r==13) {
    if (!s.added()) return "";
    return number(batch.evolveShared?"Apply +%d to shared":"Apply +%d",s.amount);
  }
  if (r==14) return !c ? (batchPhrase<0 ? "":"Play"):c==1 ? "Stop":"Cancel";
  return "";
}

static void suggestionTap(int r,int c) {
  auto& s=batch.suggestion;
  if (!r) {
    suggestMenu=false;
    batch.op=BatchOp::fill;
    rhythmDirty=false;
    if (batchPhrase>=0) appPublishProjectEdit();
    return;
  }
  if (r==8) {
    suggestionPage=suggestionPage<(s.end-1)/16 ? suggestionPage+1:s.start/16;
    return;
  }
  if (r==2 && s.soundCount>1) s.sound=(s.sound+1)%s.soundCount;
  else if (r>=4 && r<=6 && s.has(r-4)) s.style=r-4;
  else if (r==7) s.style=-1;
  else if (r>=9 && r<=12 && s.available.has(suggestionRow(r,c))) s.toggleRest(suggestionRow(r,c));
  else return;
  s.checkTails();
  rhythmDirty=batchPhrase>=0;
}
