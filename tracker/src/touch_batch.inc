// Temporary editor for a selection on one Phrase track.
static Batch batch;
static HumanChoices choices;
static bool batchOpen;
static int batchPhrase=-1, batchInstrument=-1;
static void loadBatchEQ() {
  auto& p=chipnomadState->project;
  auto& row=p.phrases[batchPhrase].rows[batch.first()];
  instrumentEQDefaults(&batch.eq);
  batch.bypass=false;
  if (batch.scope==0) {
    for (int b=0;b<3;b++) {
      if (row.noteEQ.hz[b]) batch.eq.bands[b].frequency=row.noteEQ.hz[b];
      batch.eq.bands[b].gain=row.noteEQ.gain[b];
    }
    batch.bypass=row.noteEQ.bypass;
  } else if (batch.scope==1 && batchInstrument>=0) {
    auto& inst=p.instruments[batchInstrument];
    if (inst.eq<PROJECT_EQ_BANKS) batch.eq=p.eqBanks[inst.eq];
    batch.bypass=inst.eqBypass;
  } else if (batch.scope==2) {
    batch.eq=p.masterEQ;
    batch.bypass=p.grooveSettings.masterBypass;
  }
}
static void openBatch(int op) {
  if (!batch.mask || touchPhraseIndex()<0) return;
  batchPhrase=touchPhraseIndex();
  auto& p=chipnomadState->project;
  auto& row=p.phrases[batchPhrase].rows[batch.first()];
  batchInstrument=touchFXInstrument(batch.first());
  if (batchInstrument>=PROJECT_MAX_INSTRUMENTS) batchInstrument=cInstrument;
  if (batchInstrument>=PROJECT_MAX_INSTRUMENTS ||
      p.instruments[batchInstrument].type==InstrumentType::none) batchInstrument=-1;
  batch.op=BatchOp(op);
  humanMenu=batch.op==BatchOp::humanize;
  batch.instrument=batchInstrument<0 ? 0:batchInstrument;
  batch.note=row.note<p.pitchTable.length ? row.note:sampleRoot(p.pitchTable);
  batch.volume=row.volume==EMPTY_VALUE_16 ? 100:row.volume;
  batch.scope=0;
  if (batch.fill>=5) batch.fx=row.fx[batch.fill-5];
  if (batch.op==BatchOp::eq) loadBatchEQ();
  batchOpen=true;
  if (humanMenu) {
    choices.suggest(batch);
    appPublishProjectEdit();
  }
}
static const char* batchText(int r,int c) {
  static char buf[64];
  const char* names[]={"Timing","Humanize","Swing","Autofill","EQ"};
  if (!r) return humanMenu ? "< Cancel Humanize":"< Selection";
  if (r==1) {
    int notes=0;
    auto& p=chipnomadState->project;
    for (int i=0;i<16;++i)
      if ((batch.mask&(1u<<i)) && p.phrases[batchPhrase].rows[i].note<p.pitchTable.length) ++notes;
    if (humanMenu) snprintf(buf,sizeof(buf),"T%d   %d steps   %d notes",*pSongTrack+1,batch.count(),notes);
    else if (batch.op==BatchOp::swing && batch.scope) {
      if (batch.scope==2) return "Swing   All tracks";
      return number("Swing   Track %d",*pSongTrack+1);
    } else if (batch.op==BatchOp::eq && batch.scope) return batch.scope==1?"Instrument EQ":"Master EQ   All tracks";
    else snprintf(buf,sizeof(buf),"%s   T%d   %d steps",names[int(batch.op)],*pSongTrack+1,batch.count());
    return buf;
  }
  if (r==13) return humanMenu ? "Done":"Apply";
  if (r==14) return !c?"Play":c==1?"Stop":"Cancel";
  if (r<2 || r>11) return "";
  const char* text=nullptr;
  if (batch.op==BatchOp::timing && r==2) text=number("Shift %+d ticks",batch.delta);
  if (batch.op==BatchOp::humanize) {
    if (r==2) text=number("Timing +/- %d ticks",batch.jitter);
    if (r==3) text=number("Velocity +/- %d%%",batch.velocity);
    if (r==4) text=number("Feel %d%%",batch.feel);
    if (r==5) text=number(batch.eager<0?"Eager %d%% early":"Eager %d%% late",std::abs(batch.eager));
    if (r==6) text=number("Length OFF +/- %d%%",batch.duration);
    if (r==7) return "Shuffle";
    if (r>=8 && r<=11) {
      const char* labels[]={"Original","Latest","Previous","Older"};
      if (r-9>=choices.count) return "";
      snprintf(buf,sizeof(buf),"%s%s",choices.current==r-9 ? "> ":"",labels[r-8]);
      return buf;
    }
  }
  if (batch.op==BatchOp::swing) {
    if (r==2) text=batch.scope==0?"Selection":batch.scope==1?"Track":"Global";
    if (r==3) text=batch.division?"SP  1/8":"MPC  1/16";
    if (r==4) text=batch.amount ? number("Swing %d%%",batch.amount):"Inherit";
    if (r==5 && c==1 && batch.amount) {
      auto ticks=chipnomadState->project.grooves[0].speed[0];
      if (!ticks || ticks==EMPTY_VALUE_8) return "";
      snprintf(buf,sizeof(buf),"+%d ticks at %d/step",swingTicks(batch.groove(),batch.division?2:1,ticks),ticks);
      return buf;
    }
    if (r==6 && c==1) return batch.division ? "Steps 3-4, 7-8...":"Steps 2, 4, 6...";
  }
  if (batch.op==BatchOp::fill) {
    const char* values[]={"Full hit","Note","Instrument","Volume","Timing","FX 1","FX 2","FX 3"};
    if (r==2) text=values[batch.fill];
    if (r==3) text=number("Every %d steps",batch.interval);
    if (r==4) text=number("Hits %d",batch.pulses);
    if (r==5 && (batch.fill==0 || batch.fill==1)) text=noteName(&chipnomadState->project,batch.note);
    if (r==6 && (batch.fill==0 || batch.fill==2)) text=number("Instrument %d",batch.instrument);
    if (r==7 && (batch.fill==0 || batch.fill==3)) text=number("Volume %d",batch.volume);
    if (r==5 && batch.fill>=5) {
      if (batch.fx.command>=fxTotalCount) return c==1?"First step has no FX":"";
      snprintf(buf,sizeof(buf),"%s   %d",fxNames[batch.fx.command].name,EffectEditor::display(batch.fx));
      text=buf;
    }
    if (r==8 && batch.fill==4) text=number("Timing %+d",batch.delta);
    if (r==9 && c==1) {
      int count=0;
      auto& phrase=chipnomadState->project.phrases[batchPhrase];
      for (int i=0;i<16;++i) count+=batch.fillTarget(i,phrase.rows[i]);
      return number("Write to %d steps",count);
    }
  }
  if (batch.op==BatchOp::eq) {
    auto& band=batch.eq.bands[batch.band];
    if (r==2) text=batch.scope==0?"Note EQ":batch.scope==1?
      (batchInstrument<0?"No instrument":number("Instrument %d",batchInstrument)):"Master EQ";
    if (r==3) text=batch.band==0?"Low":batch.band==1?"Mid":"High";
    if (r==4) text=number("%d Hz",band.frequency);
    if (r==5) { snprintf(buf,sizeof(buf),"%+.1f dB",instrumentEQGainDb(band.gain)); text=buf; }
    if (r==6) text=batch.bypass?"Bypassed":"EQ on";
    if (r==7) return c==1?"Reset EQ":"";
  }
  if (!text) return "";
  return c==1 ? text:!c?"-":"+";
}
static void batchTap(int r,int c) {
  if (!r || (r==14 && c==2) || (r==13 && batch.op==BatchOp::humanize && choices.current<0)) {
    batchOpen=false;
    appPublishProjectEdit();
    return;
  }
  if (r==14) { transport(c); return; }
  auto& p=chipnomadState->project;
  if (r==13) {
    if (batch.op==BatchOp::fill && batch.fill>=5 && batch.fx.command>=fxTotalCount) {
      screenMessage(MESSAGE_TIME,"Set FX on first step"); return;
    }
    if (humanMenu) batch=choices.options[choices.current];
    if (!writeBatch(batch,batchInstrument)) { screenMessage(MESSAGE_TIME,"Cannot apply selection"); return; }
    batchOpen=false;
    tools=Dock::closed;
    appPublishProjectEdit();
    return;
  }
  int d=c==0?-1:1;
  auto change=[&](int& field,int lo,int hi,int big=1) {
    field=std::clamp(field+d*(c==1 ? big:1),lo,hi);
  };
  if (batch.op==BatchOp::timing) change(batch.delta,-5,5);
  if (batch.op==BatchOp::humanize) {
    if (r==2) change(batch.jitter,0,5);
    if (r==3) change(batch.velocity,0,100,10);
    if (r==4) change(batch.feel,0,100,10);
    if (r==5) change(batch.eager,-100,100,10);
    if (r==6) change(batch.duration,0,100,10);
    if (r>=2 && r<=6) choices.adjust(batch);
    if (r==7) choices.shuffle(batch);
    if (r>=8 && r<=11) choices.choose(batch,r-9);
    if (r>=2) appPublishProjectEdit();
  }
  if (batch.op==BatchOp::swing) {
    if (r==2) batch.scope=(batch.scope+d+3)%3;
    if (r==3) batch.division^=1;
    if (r==4) {
      if (!batch.amount) batch.amount=50;
      else if (batch.amount==50 && d<0) batch.amount=0;
      else change(batch.amount,50,75,5);
    }
  }
  if (batch.op==BatchOp::fill) {
    if (r==2) {
      batch.fill=(batch.fill+d+8)%8;
      if (batch.fill>=5) batch.fx=p.phrases[batchPhrase].rows[batch.first()].fx[batch.fill-5];
    }
    if (r==3) { change(batch.interval,1,16); batch.pulses=std::min(batch.pulses,batch.interval); }
    if (r==4) change(batch.pulses,1,batch.interval);
    if (r==5 && batch.fill>=5 && batch.fx.command<fxTotalCount) {
      int low=0,high=255,value=EffectEditor::display(batch.fx);
      touchFXLimits(touchFXInstrument(batch.first()),batch.fx.command,low,high);
      if (EffectEditor::bipolar(batch.fx.command)) { low=-128; high=127; }
      change(value,low,high,10);
      batch.fx.value=uint8_t(value);
    } else if (r==5 && batch.fill<2) change(batch.note,0,int(p.pitchTable.length)-1,12);
    if (r==6) change(batch.instrument,0,PROJECT_MAX_INSTRUMENTS-1,10);
    if (r==7) change(batch.volume,0,127,10);
    if (r==8) change(batch.delta,-5,5);
  }
  if (batch.op==BatchOp::eq) {
    if (r==2) { batch.scope=(batch.scope+d+3)%3; loadBatchEQ(); }
    if (r==3) batch.band=(batch.band+d+3)%3;
    auto& band=batch.eq.bands[batch.band];
    if (r==4) band.frequency=std::clamp(int(band.frequency*(d<0?.90:1.11)+.5),20,20000);
    if (r==5) {
      if (band.shape==EQShape::off || band.shape==EQShape::lowCut || band.shape==EQShape::highCut)
        band.shape=batch.band==0?EQShape::lowShelf:batch.band==1?EQShape::bell:EQShape::highShelf;
      band.gain=std::clamp(int(band.gain)+d*(c==1?6:1),-30,30);
    }
    if (r==6) batch.bypass=!batch.bypass;
    if (r==7) { instrumentEQDefaults(&batch.eq); batch.bypass=false; }
  }
}
