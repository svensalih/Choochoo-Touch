// Suggest is an optional subpage of Autofill. Back returns to the exact
// manual settings without leaving a preview in the mixer.
static int suggestionPage;
static RhythmReference referenceChoices[PROJECT_MAX_TRACKS];
static int referenceCount;
static bool sharedSource,irregularSource;
static RhythmReference readReference(int ref) {
  RhythmReference map;
  map.scan(chipnomadState->project,batchSong,batchTrack,batchBar,batchPhrase,ref,loop);
  return map;
}
static bool sameSuggestionSource() {
  const auto& s=batch.suggestion;
  return !s.relative() || readReference(s.reference.track)==s.reference;
}
static void chooseReference() {
  referenceCount=0;
  sharedSource=irregularSource=false;
  for (int t=0;t<PROJECT_MAX_TRACKS;++t) {
    const auto ref=readReference(t);
    if (ref.state==RhythmReference::Ready) referenceChoices[referenceCount++]=ref;
    if (ref.state==RhythmReference::Shared) sharedSource=true;
    if (ref.state==RhythmReference::Irregular) irregularSource=true;
  }
  suggestView=SuggestView::pick;
}
static const char* referenceName(const RhythmReference& ref) {
  const auto& p=chipnomadState->project;
  if (ref.track<0 || ref.track>=PROJECT_MAX_TRACKS) return "";
  const char* name=p.trackNames[ref.track];
  if (!name[0] && ref.instrument>=0 && ref.instrument<PROJECT_MAX_INSTRUMENTS)
    name=p.instruments[ref.instrument].name;
  return name;
}
static int suggestionStyle(int r,int c) {
  if (suggestView==SuggestView::pattern)
    return r==6 ? RhythmSuggestions::DoubleTresillo:RhythmSuggestions::Offbeat+(r-4)*2+c;
  if (suggestView!=SuggestView::linked) return r-4;
  return r==4 ? c : r==5 ? RhythmSuggestions::Between:RhythmSuggestions::With;
}

static void openSuggestions(bool fixed) {
  auto& p=chipnomadState->project;
  auto& s=batch.suggestion;
  const auto& ph=::touch::readPhrase(p,batchPhrase);
  if (fixed && !RhythmSuggestions::supportsPatterns(ph)) {
    screenMessage(MESSAGE_TIME,ph.steps()==16 ? "Pattern needs Cycle off":"Use a 16-step Phrase");
    return;
  }
  s.begin(p,ph,batch.mask,batch.instrument,batchPhrase>=0 ? fillTranspose(p):0,fixed);
  if (!s.soundCount) { screenMessage(MESSAGE_TIME,"Select an instrument first");return; }
  if (!s.capacity) {
    screenMessage(MESSAGE_TIME,s.start>=s.end ? "Select steps inside Cycle":"No free steps in selection");
    return;
  }
  suggestionPage=s.start/16;
  suggestionRevision=editHistoryRevision();
  batch.op=BatchOp::suggest;
  suggestView=fixed ? SuggestView::pattern:SuggestView::local;
  suggestMenu=true;
  rhythmDirty=batchPhrase>=0;
}
static int suggestionRow(int r,int c) { return suggestionPage*16+(r-9)*4+c; }
static const char* suggestionText(int r,int c) {
  const auto& s=batch.suggestion;
  static char buf[64];
  if (suggestView==SuggestView::pick && r<14) {
    if (!r) return "< Suggestions";
    if (r==1) return "Choose reference";
    if (r==2) return referenceCount ? "Written steps":"No matching track";
    if (r>=3 && r<3+referenceCount) {
      const auto& ref=referenceChoices[r-3];
      snprintf(buf,sizeof(buf),"T%d  %.15s",ref.track+1,referenceName(ref));
      return buf;
    }
    if (r==10 && sharedSource) return "Shared? Make unique";
    if (r==11 && irregularSource) return "Check speed or jumps";
    if (r==12 && s.linked()) return "No reference";
    return "";
  }
  if (!r) return s.fixed ? "< Autofill   Pattern":"< Autofill";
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
    if (s.fixed) {
      if (s.style<RhythmSuggestions::Offbeat || s.style>=RhythmSuggestions::Total) return "Choose a pattern";
      const auto& figure=RhythmSuggestions::figures[s.style-RhythmSuggestions::Offbeat];
      int total=0,matched=0,extra=0;
      for (int i=0;i<16;++i) if (batch.mask.has(i)) {
        if (figure.contains(i)) {
          ++total;
          if (s.written.has(i) || s.added().has(i)) ++matched;
        } else if (s.written.has(i)) ++extra;
      }
      if (!total) return "Outside selection";
      if (extra) snprintf(buf,sizeof(buf),"%d of %d   %d extra",matched,total,extra);
      else snprintf(buf,sizeof(buf),"%d of %d",matched,total);
      return buf;
    }
    if (!s.capacity) return "Tap X to free a step";
    if (s.relative()) snprintf(buf,sizeof(buf),"Add %d   Fits %d",s.amount,s.addedCount());
    else snprintf(buf,sizeof(buf),"Add %d of %d",s.amount,s.capacity);
    return buf;
  }
  if (r>=4 && r<=6) {
    if (s.fixed) return RhythmSuggestions::figures[suggestionStyle(r,c)-RhythmSuggestions::Offbeat].name;
    if (s.linked()) {
      if (r==4) {
        const char* labels[]={"Even","Push","Answer"};
        return s.has(c) ? labels[c]:"";
      }
      return number(r==5 ? "Between T%d   Gaps":"With T%d   Same steps",s.reference.track+1);
    }
    const char* names[]={"Even    Spread hits","Push    Before beats","Answer  Echo motif"};
    return s.has(r-4) ? names[r-4]:"";
  }
  if (r==7) {
    if (!c) return "Original";
    if (s.fixed) return "";
    if (!s.linked()) return "Use track >";
    snprintf(buf,sizeof(buf),"T%d %.6s >",s.reference.track+1,referenceName(s.reference));
    return buf;
  }
  if (r==8) {
    if (s.fixed) return "+ New  * Yours  X Rest";
    if (s.start/16==(s.end-1)/16) {
      if (s.linked()) return number("| T%d   ~ Mixed   X Rest",s.reference.track+1);
      return "+ New   Tap for rest";
    }
    snprintf(buf,sizeof(buf),"%02d-%02d   Next >",suggestionPage*16+1,std::min(s.limit,16*(suggestionPage+1)));
    return buf;
  }
  if (r>=9 && r<=12) {
    const int i=suggestionRow(r,c);
    if (i>=s.limit || !batch.mask.has(i)) return "";
    if (s.linked()) {
      const auto& ref=s.reference;
      char mark=s.excluded.has(i)?'X':s.added().has(i)?'+':s.written.has(i)?'*':s.available.has(i)?' ':'-';
      const char tag=ref.unsafe.has(i)?'?':ref.hits.has(i)?(ref.gaps.has(i)?'~':'|'):' ';
      snprintf(buf,sizeof(buf),"%c%02d%c",mark,i+1,tag);
      return buf;
    }
    return number(s.excluded.has(i)?"X%02d":s.added().has(i)?"+%02d":
                  s.written.has(i)?"*%02d":s.available.has(i)?"%02d":"-%02d",i+1);
  }
  if (r==13) {
    if (!s.added()) {
      if (s.fixed && s.style>=0) return "No new hits";
      if (!s.relative()) return "";
      return s.style==RhythmSuggestions::With ? "No free hits":"No free gaps";
    }
    return number(batch.evolveShared?"Apply +%d to shared":"Apply +%d",s.addedCount());
  }
  if (r==14) return !c ? (batchPhrase<0 ? "":"Play"):c==1 ? "Stop":"Cancel";
  return "";
}

static void suggestionTap(int r,int c) {
  auto& s=batch.suggestion;
  if (suggestView==SuggestView::pick) {
    if (r>=3 && r<3+referenceCount) s.setReference(referenceChoices[r-3]);
    else if (r==12 && s.linked()) s.setReference({});
    else if (r) return;
    suggestView=s.linked() ? SuggestView::linked:SuggestView::local;
    rhythmDirty=batchPhrase>=0;
    return;
  }
  if (!s.fixed && r==7 && c==1) { chooseReference();return; }
  if (!r) {
    suggestMenu=false;
    batch.op=BatchOp::fill;
    rhythmDirty=false;
    if (batchPhrase>=0) appPublishProjectEdit();
    return;
  }
  if (r==8) {
    if (s.fixed) return;
    suggestionPage=suggestionPage<(s.end-1)/16 ? suggestionPage+1:s.start/16;
    return;
  }
  if (r==2 && s.soundCount>1) s.sound=(s.sound+1)%s.soundCount;
  else if (r>=4 && r<=6) {
    int style=suggestionStyle(r,c);
    if (style<RhythmSuggestions::Between && !s.has(style)) return;
    s.style=style;
  }
  else if (r==7) s.style=-1;
  else if (r>=9 && r<=12 && s.available.has(suggestionRow(r,c))) s.toggleRest(suggestionRow(r,c));
  else if (s.fixed && r>=9 && r<=12) {
    const int step=suggestionRow(r,c);
    const auto& ph=::touch::readPhrase(chipnomadState->project,batchPhrase);
    screenMessage(MESSAGE_TIME,!batch.mask.has(step) ? "Outside selection":
        s.written.has(step) ? "Your hit stays":
        evolveFill::blank(ph.rows[step]) ? "Protected step":blockedStep(ph.rows[step]));
    return;
  }
  else return;
  s.checkTails();
  rhythmDirty=batchPhrase>=0;
}
