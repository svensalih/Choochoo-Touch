// Suggest is an optional subpage of Autofill. Back returns to the exact
// manual settings without leaving a preview in the mixer.
static int suggestionPage;
static int namedStyle,namedShift,patternAmountInput;
static constexpr int patternGrids[]={4,8,16};
static RhythmReference referenceChoices[PROJECT_MAX_TRACKS];
static int referenceCount;
static bool sharedSource,irregularSource;
static RhythmReference readReference(int ref) {
  RhythmReference map;
  map.scan(chipnomadState->project,batchSong,batchTrack,batchBar,batchPhrase,ref,loop);
  return map;
}
static void scanPatternClock(Project& p,const Phrase& ph) {
  auto& s=batch.suggestion;
  RhythmReference::Cursor next{batchSong,batchTrack,batchBar,15};
  s.groove.scan(p,ph,batchTrack);
  const bool follows=!s.groove.irregular && batchPhrase>=0 && next.id(p)==batchPhrase &&
      next.advance(p,ph,loop);
  s.wrapTails=follows && next.id(p)==batchPhrase;
  if (follows && !s.wrapTails) s.groove.successor(p,p.phrases[next.id(p)],batchTrack);
}
// Use the UI playback snapshot. If transport changes the available timing
// while auditioning, preview the figure without an additional offset until timing is safe again.
static bool refreshPatternClock() {
  auto& s=batch.suggestion;
  if (!suggestMenu || !s.fixed) return false;
  const auto* live=chipnomadGetPlaybackStatus(chipnomadState);
  auto& p=chipnomadState->project;
  const auto reason=s.clockStatus(p,live->transportPlaying ? &live->tracks[batchTrack]:nullptr);
  const bool changed=s.groove.changed(p,batchTrack);
  if (!changed && s.groove.status==reason) return false;
  if (changed) scanPatternClock(p,::touch::readPhrase(p,batchPhrase));
  s.groove.status=reason;
  s.checkTails();
  touchInvalidate();
  if (s.needsClock()) rhythmDirty=batchPhrase>=0;
  return s.needsClock();
}
static bool sameSuggestionSource() {
  const auto& s=batch.suggestion;
  if (s.fixed && (s.accent.mode!=PatternAccent::Flat || s.humanActive())) {
    auto check=s.accent;
    check.scan(chipnomadState->project,batchPhrase,batchSong,batchTrack,batchBar);
    const uint16_t added=s.added().bits[0];
    if (s.humanActive() && check.protectedLevels(added)!=s.accent.protectedLevels(added)) return false;
    return check.render(s.target(s.style).bits[0],s.shift,s.added().bits[0],s.sounds[s.sound].level).soft==
           s.levels().soft;
  }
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
  // Check a possible cut at the bar line only on a known repeat.
  if (fixed) {
    s.accent.scan(p,batchPhrase,batchSong,batchTrack,batchBar);
    scanPatternClock(p,ph);
  }
  patternPad=PatternPad::none;
  suggestionPage=s.start/16;
  suggestionRevision=editHistoryRevision();
  batch.op=BatchOp::suggest;
  suggestView=fixed ? SuggestView::pattern:SuggestView::local;
  suggestMenu=true;
  if (fixed) refreshPatternClock();
  rhythmDirty=batchPhrase>=0;
}
static int suggestionRow(int r,int c) { return suggestionPage*16+(r-9)*4+c; }
// Sixteen signed choices plus a separate zero, or one choice per grid slot.
// Keep the lower four rows visible and lock editing there until a number is chosen.
static int padValue(int r,int c) {
  const int index=(r-4)*4+c;
  return patternPad==PatternPad::hits ? index+1:r==8 ? 0:index<8 ? index-8:index-7;
}
static bool suggestionFocus(int r,int c) {
  const auto& s=batch.suggestion;
  if (suggestView==SuggestView::pick)
    return r>=3 && r<3+referenceCount && referenceChoices[r-3].track==s.reference.track;
  if (r>=9 && r<=12) return s.added().has(suggestionRow(r,c));
  if (patternPad==PatternPad::amount) return false;
  if (suggestView==SuggestView::human) {
    if (r==7) return c ? s.human.bypass:s.compare;
    return r==4 && c==int(s.human.softOnly);
  }
  if (suggestView==SuggestView::groove) {
    if (r==7) return c==2 ? s.humanActive() && !s.compare:c ? s.groove.bypass:s.compare;
    if (r==8) return c && !s.compare && !s.groove.bypass &&
        s.groove.mode==(c==1 ? PatternGroove::Swing8:PatternGroove::Swing16);
    if (r==5) return s.groove.mode!=PatternGroove::Straight && c==int(s.groove.softOnly);
    return r==4 && !s.compare && c==(s.groove.bypass ? 0:int(s.groove.mode));
  }
  if (suggestView==SuggestView::accent) {
    if (r==7) return c ? s.accent.bypass:s.compare;
    return (r==4 || r==5) && !s.compare && !s.accent.bypass && int(s.accent.mode)==(r-4)*3+c;
  }
  if (patternPad!=PatternPad::none) {
    if (r<4 || r>8) return false;
    return patternPad==PatternPad::hits ? r<8 && s.hits==padValue(r,c):s.shift==padValue(r,c);
  }
  if (r==7) return !c && (s.style<0 || s.compare);
  if (suggestView==SuggestView::euclidean) return r==6 && s.grid==patternGrids[c];
  return r>=4 && r<=6 && !s.compare && s.style==suggestionStyle(r,c);
}
static bool adjustSuggestion(int r,int startX,int x,int w,bool finish,bool& dragging) {
  auto control=rhythmControl(r);
  if (!control.field) return false;
  if (batch.suggestion.fixed && !dragging && std::abs(x-startX)<std::max(6,w/40)) return false;
  dragging=!finish;
  const auto rail=waveArea(w);
  control.set(control.at(std::clamp(x-rail.left,0,rail.width-1),rail.width),finish);
  return true;
}
static const char* humanText(const RhythmSuggestions& s,int r,int c) {
  const auto& h=s.human;
  static char text[64];
  if (!r) return "< Groove     Human";
  if (r==3) {
    if (s.compare) return "Hearing original";
    if (!s.added()) return "No new hits";
    if (h.bypass) return "Hearing Human off";
    if (s.grooveMissing()) return "Check Groove";
    if (!h.amount) return "Human off";
    if (s.groove.status!=PatternGroove::Ready) return s.groove.reason();
    if (s.groove.collision) return "Hits cross. Use less";
    if (!s.humanHits()) return "No soft hits";
    const auto edit=s.changes();
    if (edit.keep.bits[0]&edit.human.bits[0]) return "Inherited level kept";
    snprintf(text,sizeof(text),"%d of %d hits   Take %u",__builtin_popcount(edit.human.bits[0]),
             s.addedCount(),unsigned(h.take+1));
    return text;
  }
  if (r==4) return !c ? "All new":h.softOnly || s.softHits() ? "Soft only":"";
  if (r==5) {
    if (!h.amount) return "Raise Amount to hear";
    snprintf(text,sizeof(text),"+/-%.4g ms  +/-%.4g%%",h.amount*.12,h.amount*.16);
    return text;
  }
  if (r==6) return number("Amount  %d %%",h.amount);
  if (r==7 && c) return h.bypass ? "Hear Human":h.amount ? "Human A/B":"";
  if (r==8) return !h.amount ? "":c ? "Shuffle":h.take ? "Previous":"";
  if (r>=9 && r<=12) {
    const int i=suggestionRow(r,c);
    if (s.added().has(i)) {
      const auto edit=s.audibleChanges();
      if (edit.human.has(i)) snprintf(text,sizeof(text),"+%02d %+.1f",i+1,h.micros(i)/1000.);
      else snprintf(text,sizeof(text),"+%02d 0",i+1);
      return text;
    }
  }
  return nullptr;
}
static const char* grooveText(const RhythmSuggestions& s,int r,int c) {
  const auto& g=s.groove;
  const bool straight=g.mode==PatternGroove::Straight;
  static char text[64];
  if (!r) return s.style==s.Euclidean ? "< Euclidean   Groove":"< Pattern   Groove";
  if (r==3) {
    if (s.compare) return "Hearing original";
    if (!s.added()) return "No new hits";
    if ((straight || g.swing()) && g.inherited!=PatternGroove::NoSwing) return g.inheritedLabel();
    if (g.bypass) return "Hearing Straight";
    if (g.collision && s.humanActive()) return "Hits cross. Use less";
    if (g.status!=PatternGroove::Ready) return g.reason();
    if (s.humanMissing()) return "No soft hits in Human";
    if (straight && s.humanActive()) return number("Human  %d %%",s.human.amount);
    if (straight) {
      const int division=s.suggestedDivision();
      return division ? number("Try Swing 1/%d",division):"No added timing";
    }
    if (!g.intensity()) return "No added timing";
    if (g.collision) return "Hits cross. Use less";
    if (!s.candidates()) return "No soft hits";
    if (g.swing()) {
      if (!s.timed()) {
        const int division=s.suggestedDivision();
        return division ? number("No move. Try 1/%d",division):"No steps move";
      }
      snprintf(text,sizeof(text),"%d of %d late  +%.4g ms",__builtin_popcount(s.timed().bits[0]),
          s.addedCount(),g.micros()/1000.);
      return text;
    }
    snprintf(text,sizeof(text),"%d of %d %s  %+.1f ms",__builtin_popcount(s.timed().bits[0]),
        s.addedCount(),g.mode==PatternGroove::Early ? "early":"late",g.micros()/1000.);
    return text;
  }
  if (r==4) return !c ? "Straight":c==1 ? "Laid Back":"Ahead";
  if (r==5) {
    if (straight) return !c ? "+ New  * Yours":"X Rest";
    return !c ? "All new":g.softOnly || s.softHits() ? "Soft only":"";
  }
  if (r==6 && g.swing()) {
    snprintf(text,sizeof(text),"Amount %d%%  %d tick%s",g.intensity(),g.ticks(),g.ticks()==1 ? "":"s");
    return text;
  }
  if (r==6) return straight ? "":number("Amount  %d %%",g.amount);
  if (r==7 && c==2) return s.human.amount ? "Human *":"Human >";
  if (r==7 && c && !g.bypass && s.blocked()) return "";
  if (r==7 && c && s.human.amount) return g.bypass ? "Hear all":"Groove A/B";
  if (r==7 && c) return g.bypass ? "Hear groove":g.micros() ? "Straight A/B":"";
  if (r==8) {
    if (!c) return s.compare ? "":"Accent >";
    return c==1 ? "Swing 1/8":"Swing 1/16";
  }
  if (r>=9 && r<=12) {
    const int i=suggestionRow(r,c);
    if (s.added().has(i)) {
      const int us=s.newOffset(i,s.audibleChanges());
      if (us) snprintf(text,sizeof(text),"+%02d %+.*f",i+1,us%1000 ? 1:0,us/1000.);
      else snprintf(text,sizeof(text),"+%02d 0",i+1);
      return text;
    }
  }
  return nullptr; // shared pattern labels and transport
}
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
  if (patternPad==PatternPad::amount) {
    if (!r) return "< Back   Amount";
    if (r==3 && suggestView==SuggestView::groove && s.groove.swing()) {
      if (patternAmountInput<0) return s.groove.mode==PatternGroove::Swing8 ? "0  25  50  75  100 %":"0  50  100 %";
      snprintf(buf,sizeof(buf),"%d %%  >  %d %%",patternAmountInput,s.groove.snap(patternAmountInput));
      return buf;
    }
    if (r==3) return patternAmountInput<0 ? "0 to 100 %":number("%d %%",patternAmountInput);
    if (r>=4 && r<=6) return number("%d",1+(r-4)*3+c);
    if (r==7) return !c ? "Erase":c==1 ? "0":"Set";
    if (r==8 || r==13) return "";
  } else if (patternPad!=PatternPad::none) {
    const bool hits=patternPad==PatternPad::hits;
    if (!r) return hits ? "< Back     Choose hits":"< Back    Shift steps";
    if (r>=4 && r<=7) {
      const auto v=padValue(r,c);
      if (hits && v>s.grid) return "";
      return number(hits ? "%d":"%+d",v);
    }
    if (r==8) return hits ? number("Grid  1/%d",s.grid):"0";
    if (r==13) return "";
  }
  if (r==13 && s.comparing()) return "";
  if (r==13 && s.blocked()) {
    if (s.humanActive() && !s.grooveMissing())
      return suggestView!=SuggestView::human ? "Check Human >":
          s.groove.collision ? "Hearing Straight":"Human off";
    if (suggestView!=SuggestView::groove) return "Check Groove >";
    return s.groove.swing() && s.groove.inherited!=PatternGroove::NoSwing ? "Use Straight":"Hearing Straight";
  }
  if (suggestView==SuggestView::groove) {
    if (auto* text=grooveText(s,r,c)) return text;
  } else if (suggestView==SuggestView::human) {
    if (auto* text=humanText(s,r,c)) return text;
  }
  if (suggestView==SuggestView::accent) {
    const auto& a=s.accent;
    const auto mix=s.levels();
    if (!r) return s.style==s.Euclidean ? "< Euclidean   Accent":"< Pattern   Accent";
    if (r==3) {
      if (s.compare) return "Hearing original";
      if (!s.added()) return "No new hits";
      if (a.bypass) return "Hearing Flat";
      if (a.mode==PatternAccent::Flat) return "New hits only";
      if (!mix.soft) return "No contrast";
      const int soft=__builtin_popcount(mix.soft);
      snprintf(buf,sizeof(buf),"%d strong   %d soft",s.addedCount()-soft,soft);
      return buf;
    }
    if (r==4 || r==5) return PatternAccent::names[(r-4)*3+c];
    if (r==6) {
      if (a.mode==PatternAccent::Flat) return number("All at %d",s.sounds[s.sound].level);
      snprintf(buf,sizeof(buf),"Amount %d%%  %d / %d",a.amount,s.sounds[s.sound].level,mix.low);
      return buf;
    }
    if (r==7 && c) return a.bypass ? "Hear accent":a.mode==PatternAccent::Flat ? "":"Flat A/B";
    if (r==8) {
      const bool random=a.mode==PatternAccent::Random;
      if (mix.kept && a.variableEnd && a.protectEnd) return random ? "Shuffle   Cycle guard":"Cycle protects levels";
      if (mix.kept) return number(random ? "Shuffle   Keep %02d":"Keep %02d for next hit",__builtin_ctz(mix.kept)+1);
      return random ? "Shuffle":"+ New  * Yours  X Rest";
    }
    if (r>=9 && r<=12) {
      const int i=suggestionRow(r,c);
      if (s.added().has(i)) {
        snprintf(buf,sizeof(buf),"+%02d %d",i+1,s.hitLevel(i,s.audibleChanges()));
        return buf;
      }
    }
  }
  if (!r && suggestView==SuggestView::euclidean) return "< Autofill  Euclidean";
  if (!r) return s.fixed ? "< Autofill   Pattern":"< Autofill";
  if (r==1) {
    if (s.tailRisk) {
      snprintf(buf,sizeof(buf),"%sTail risk  %02d > %02d",batch.evolveShared?"Shared  ":"",s.tailFrom,s.tailTo);
      return buf;
    }
    if (batchPhrase<0) return "New Phrase after Apply";
    snprintf(buf,sizeof(buf),"T%d Ph%d%s",batchTrack+1,batchPhrase,batch.evolveShared?" Shared":"");
    return buf;
  }
  if (r==2) {
    const auto& src=s.sounds[s.sound];
    const auto& p=chipnomadState->project;
    auto row=src.asRow();
    FillStep hit{};
    stepSound(hit,p,row,batchPhrase<0?0:fillTranspose(p),nullptr);
    snprintf(buf,sizeof(buf),"I%02d  %s  Vol %d%s",src.instrument,hit.sound,src.level,s.soundCount>1?" >":"");
    return buf;
  }
  if (r==3) {
    if (s.fixed) {
      if (c==2) return s.style<0 ? "":(s.groove.micros() || s.human.amount) ? "Groove *":"Groove >";
      if (c) return s.style<0 ? "":s.accent.mode==PatternAccent::Flat ? "Accent >":"Accent *";
      if (s.style<RhythmSuggestions::Offbeat || s.style>=RhythmSuggestions::Total) return "Choose";
      if (s.compare) return "Original";
      const auto target=s.target(s.style);
      int total=0,matched=0,extra=0;
      for (int i=0;i<16;++i) if (batch.mask.has(i)) {
        if (target.has(i)) {
          ++total;
          if (s.written.has(i) || s.added().has(i)) ++matched;
        } else if (s.written.has(i)) ++extra;
      }
      if (!total) return "Outside";
      if (extra) snprintf(buf,sizeof(buf),"%d/%d +%d",matched,total,extra);
      else snprintf(buf,sizeof(buf),"%d of %d",matched,total);
      return buf;
    }
    if (!s.capacity) return "Tap X to free a step";
    if (s.relative()) snprintf(buf,sizeof(buf),"Add %d   Fits %d",s.amount,s.addedCount());
    else snprintf(buf,sizeof(buf),"Add %d of %d",s.amount,s.capacity);
    return buf;
  }
  if (r>=4 && r<=6) {
    if (suggestView==SuggestView::euclidean) {
      if (r==4) {
        snprintf(buf,sizeof(buf),"Hits   %d of %d",s.hits,s.grid);
        return buf;
      }
      return r==5 ? "Grid":number("1/%d",patternGrids[c]);
    }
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
    if (!c) return s.compare ? "Hear new":"Original";
    if (s.fixed) return suggestView==SuggestView::euclidean ? "< Patterns":"Euclidean >";
    if (!s.linked()) return "Use track >";
    snprintf(buf,sizeof(buf),"T%d %.6s >",s.reference.track+1,referenceName(s.reference));
    return buf;
  }
  if (r==8) {
    if (s.fixed) {
      if (s.style<0) return "+ New  * Yours  X Rest";
      if (!s.shift) return "Shift   0 steps";
      return number(std::abs(s.shift)==1 ? "Shift   %+d step":"Shift   %+d steps",s.shift);
    }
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
      if (s.compare) return "";
      if (s.fixed && s.style>=0) return "No new hits";
      if (!s.relative()) return "";
      return s.style==RhythmSuggestions::With ? "No free hits":"No free gaps";
    }
    return number(batch.evolveShared?"Apply +%d to shared":"Apply +%d",s.addedCount());
  }
  if (r==14) return !c ? (batchPhrase<0 ? "":"Play"):c==1 ? "Stop":"Cancel";
  return "";
}

static void explainPatternStep(int step) {
  const auto& s=batch.suggestion;
  const auto& ph=::touch::readPhrase(chipnomadState->project,batchPhrase);
  screenMessage(MESSAGE_TIME,!batch.mask.has(step) ? "Outside selection":
      s.written.has(step) ? "Your hit stays":
      evolveFill::blank(ph.rows[step]) ? "Protected step":blockedStep(ph.rows[step]));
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
  if (patternPad==PatternPad::amount) {
    if (!r) { patternPad=PatternPad::none;return; }
    if (r<4 || r>7) return;
    if (r==7 && c==0) { patternAmountInput=patternAmountInput<10 ? -1:patternAmountInput/10;return; }
    if (r==7 && c==2) {
      if (patternAmountInput<0) return;
      patternPad=PatternPad::none;
      s.hearDraft();
      rhythmControl(6).set(patternAmountInput);
      s.checkTails();
      return;
    }
    const int value=std::max(0,patternAmountInput)*10+(r==7 ? 0:1+(r-4)*3+c);
    if (value<=100) patternAmountInput=value;
    else screenMessage(MESSAGE_TIME,"Maximum 100 %");
    return;
  }
  if (patternPad!=PatternPad::none) {
    const bool hits=patternPad==PatternPad::hits;
    if (r==0) { patternPad=PatternPad::none;return; }
    if (r<4 || r>(hits ? 7:8)) return;
    const int value=padValue(r,c);
    if (hits && value>s.grid) return;
    patternPad=PatternPad::none;
    s.compare=false;
    rhythmControl(hits ? 4:8).set(value);
    s.checkTails();
    return;
  }
  if (r==2 || (r>=9 && r<=12)) {
    if (r==2 && s.soundCount>1) {
      s.sound=(s.sound+1)%s.soundCount;
      refreshPatternClock();
    }
    else if (r>=9 && s.available.has(suggestionRow(r,c))) s.toggleRest(suggestionRow(r,c));
    else {
      if (s.fixed && r>=9) explainPatternStep(suggestionRow(r,c));
      return;
    }
    s.checkTails();
    rhythmDirty=batchPhrase>=0;
    return;
  }
  if (r==3 && c && s.style>=s.Offbeat &&
      (suggestView==SuggestView::pattern || suggestView==SuggestView::euclidean)) {
    suggestView=c==1 ? SuggestView::accent:SuggestView::groove;
    return;
  }
  if (suggestView==SuggestView::human) {
    auto& h=s.human;
    if (!r) {
      suggestView=SuggestView::groove;
      if (!h.bypass && !s.compare) return;
      s.hearDraft();
    } else if (r==4) {
      if (c && !s.softHits() && !h.softOnly) return;
      h.softOnly=c!=0;
      s.hearDraft();
    } else if (r==6) {
      patternAmountInput=-1;patternPad=PatternPad::amount;
      return;
    } else if (r==7) {
      if (!c) { s.compare=!s.compare;h.bypass=false; }
      else if (h.amount) { h.bypass=!h.bypass;s.compare=false; }
      else return;
    } else if (r==8 && h.amount) {
      if (c) ++h.take;
      else if (h.take) --h.take;
      else return;
      s.hearDraft();
    } else return;
    s.checkTails();
    rhythmDirty=batchPhrase>=0;
    return;
  }
  if (suggestView==SuggestView::groove) {
    auto& g=s.groove;
    if (!r) {
      suggestView=s.style==s.Euclidean ? SuggestView::euclidean:SuggestView::pattern;
      if (!g.bypass) return;
      g.bypass=false;
    } else if (r==4) {
      g.mode=PatternGroove::Mode(c);
      s.hearDraft();
    } else if (r==5 && g.mode!=PatternGroove::Straight) {
      if (c && !s.softHits() && !g.softOnly) return;
      g.softOnly=c!=0;
      s.hearDraft();
    } else if (r==6 && g.mode!=PatternGroove::Straight) {
      patternAmountInput=-1;patternPad=PatternPad::amount;
      return;
    } else if (r==7) {
      if (!c) { s.compare=!s.compare;g.bypass=false; }
      else if (c==2) {
        s.hearDraft();
        s.human.open(bool(s.softHits()));
        suggestView=SuggestView::human;
      } else if ((g.micros() || s.human.amount) && !s.blocked()) { g.bypass=!g.bypass;s.compare=false; }
      else return;
    } else if (r==8 && c) {
      g.mode=c==1 ? PatternGroove::Swing8:PatternGroove::Swing16;
      s.hearDraft();
    } else if (r==8 && !s.compare) {
      suggestView=SuggestView::accent;
      g.bypass=false;
    } else return;
    s.checkTails();
    rhythmDirty=batchPhrase>=0;
    return;
  }
  if (suggestView==SuggestView::accent) {
    auto& a=s.accent;
    if (!r) {
      suggestView=s.style==s.Euclidean ? SuggestView::euclidean:SuggestView::pattern;
      if (!a.bypass) return;
      a.bypass=false;
    } else if (r==4 || r==5) {
      a.mode=PatternAccent::Mode((r-4)*3+c);
      s.compare=a.bypass=false;
    } else if (r==6) {
      if (a.mode!=PatternAccent::Flat) { patternAmountInput=-1;patternPad=PatternPad::amount; }
      return;
    } else if (r==7) {
      if (!c) { s.compare=!s.compare;a.bypass=false; }
      else if (a.mode!=PatternAccent::Flat) { a.bypass=!a.bypass;s.compare=false; }
      else return;
    } else if (r==8) {
      if (a.mode!=PatternAccent::Random) return;
      s.compare=a.bypass=false;
      if (!s.shuffleAccent()) screenMessage(MESSAGE_TIME,"No other contrast");
    } else return;
    s.checkTails();
    rhythmDirty=batchPhrase>=0;
    return;
  }
  if (s.fixed && r==7 && c==1) {
    if (suggestView==SuggestView::pattern) {
      namedStyle=s.style;namedShift=s.shift;
      suggestView=SuggestView::euclidean;
      s.style=RhythmSuggestions::Euclidean;s.shift=0;
    } else {
      suggestView=SuggestView::pattern;
      s.style=namedStyle;s.shift=namedShift;
    }
    s.compare=false;s.rebuild();rhythmDirty=batchPhrase>=0;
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
    if (s.fixed) {
      if (s.style>=0) patternPad=PatternPad::shift;
      return;
    }
    suggestionPage=suggestionPage<(s.end-1)/16 ? suggestionPage+1:s.start/16;
    return;
  }
  if (suggestView==SuggestView::euclidean && r>=4 && r<=6) {
    if (r==4) { patternPad=PatternPad::hits;return; }
    if (r!=6) return;
    const int grid=patternGrids[c];
    if (s.hits>grid) {
      screenMessage(MESSAGE_TIME,number("Lower Hits to %d",grid));return;
    }
    const auto previous=s.target(s.style);
    const bool changed=s.grid!=grid;
    s.grid=grid;s.compare=false;s.rebuild();
    if (changed && s.target(s.style)==previous) screenMessage(MESSAGE_TIME,"Same rhythm. Try 3 hits");
  }
  else if (r>=4 && r<=6) {
    int style=suggestionStyle(r,c);
    if (style<RhythmSuggestions::Between && !s.has(style)) return;
    if (s.fixed && s.style!=style) { s.shift=0;s.rebuild(); }
    s.style=style;s.compare=false;
  }
  else if (r==7) {
    if (s.fixed && s.style>=0) s.compare=!s.compare;
    else s.style=-1;
  }
  else return;
  s.checkTails();
  rhythmDirty=batchPhrase>=0;
}
