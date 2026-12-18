// The editor owns a draft. The audio thread sees a small overlay and never
// borrows the UI project, even when two instruments use the same EQ bank.
static bool eqEdited,eqCloseAfterRefresh;
static const float* spectrumFrame;
static void publishEQ() {
  EQPreview edit;
  edit.scope=EQPreview::monitor;
  if (eqEdited) {
    edit.scope=batch.scope==0 ? EQPreview::note:batch.scope==1 ? EQPreview::instrument:EQPreview::master;
    edit.target=batch.scope==0 ? batchPhrase:batchInstrument;
    edit.steps=batch.mask;
    edit.eq=batch.eq;
    edit.bypass=batch.bypass;
    edit.bypassOnly=batch.bypassOnly;
  }
  chipnomadQueueEQPreview(chipnomadState,edit);
  touchInvalidate();
}
static void openEQScope(int scope) {
  if (!scope && !eqNotes) {
    screenMessage(MESSAGE_TIME,"Select notes in Phrase");
    return;
  }
  if (scope==1 && batchInstrument<0) {
    screenMessage(MESSAGE_TIME,"No instrument on step");
    return;
  }
  batch.scope=scope;
  loadBatchEQ();
  batch.bypassOnly=true;
  eqEdited=false;
  eqCloseAfterRefresh=false;
  publishEQ();
}
static void closeEQ() {
  chipnomadQueueEQPreview(chipnomadState,{});
  eqCloseAfterRefresh=false;
  spectrumFrame=nullptr;
}
static void updateEQ(bool bypassOnly=false) {
  if (!bypassOnly) batch.bypassOnly=false;
  eqEdited=true;
  publishEQ();
}
EQDisplay displayEQ() {
  EQDisplay result{batch.eq,batch.band,chipnomadState->sampleRate,batch.bypass,spectrumFrame};
  spectrumFrame=nullptr;
  return result;
}
static const char* eqText(int r,int c) {
  static char buf[64];
  const auto& band=batch.eq.bands[batch.band];
  if (!r) return !c ? "Note EQ":c==1 ? "Instr EQ":"Master";
  if (r==1) {
    if (!batch.scope) snprintf(buf,sizeof(buf),"%d %s   Mix spectrum",eqNotes,eqNotes==1 ? "note":"notes");
    if (batch.scope==1) snprintf(buf,sizeof(buf),"Instr %d   Mix spectrum",batchInstrument);
    if (batch.scope==2) return "All tracks   Mix spectrum";
    return buf;
  }
  if (r==10) {
    const auto shape=batch.eq.bands[c].shape;
    const char* type=shape==EQShape::lowShelf ? "Low":shape==EQShape::highShelf ? "High":
      shape==EQShape::bell ? "Mid":instrumentEQShapeName(shape);
    snprintf(buf,sizeof(buf),"%d %s",c+1,type);
    return buf;
  }
  if (r==11) {
    if (!c) return number("%d Hz",band.frequency);
    snprintf(buf,sizeof(buf),"%+.1f dB",instrumentEQGainDb(band.gain));
    return buf;
  }
  if (r==12) {
    if (c!=1) return c ? "+":"-";
    snprintf(buf,sizeof(buf),"Q %.2f",instrumentEQQ(band.q));
    return buf;
  }
  if (r==13) return !c ? (batch.bypass ? "Bypassed":"Bypass"):c==1 ? "Reset":"Apply";
  if (r==14) return !c ? "Play":c==1 ? "Stop":"Cancel";
  return "";
}
static void eqTap(int r,int c) {
  if (!r && c!=batch.scope) openEQScope(c);
  if (r==10) batch.band=c;
  auto& band=batch.eq.bands[batch.band];
  if (r==12 && c!=1) {
    band.q=std::clamp(int(band.q)+(c ? 1:-1),int(kEQQMin),int(kEQQMax));
    updateEQ();
  }
  if (r==13 && c==0) { batch.bypass=!batch.bypass; updateEQ(true); }
  if (r==13 && c==1) {
    instrumentEQDefaults(&batch.eq);
    batch.bypass=false;
    updateEQ();
  }
  touchInvalidate();
}

static struct EQContact {
  int id=-1,x=0,y=0;
  bool dragging=false;
  InstrumentEQBand start{};
} eqContact;

void beginEQContact(int id,int x,int y,int w,int h) {
  eqContact={};
  if (!eqMenu || !batchOpen || id<100) return;
  int row=(id-100)/8;
  if ((row<2 || row>8) && row!=11 && !(row==12 && (id-100)%8==1)) return;
  if (row<=8) {
    const EQGraph graph(Surface{w,h,Page::batch});
    batch.band=graph.nearest(batch.eq,batch.band,x,y);
    touchInvalidate();
  }
  eqContact={id,x,y,false,batch.eq.bands[batch.band]};
}
static bool adjustEQ(int id,int x,int y,int w,int h,bool finish) {
  if (id!=eqContact.id || !validBatch()) return false;
  auto& drag=eqContact;
  int dx=x-drag.x,dy=y-drag.y;
  int r=(id-100)/8,c=(id-100)%8;
  if (!drag.dragging && std::max(std::abs(dx),r<=8 ? std::abs(dy):0)<std::max(4,w/70))
    return true; // tap selects, never jumps to a new frequency
  drag.dragging=true;
  auto& band=batch.eq.bands[batch.band];
  const Surface panel{w,h,Page::batch};
  if (r<=8) {
    EQGraph graph(panel);
    band.frequency=dx ? graph.frequency(graph.x(drag.start.frequency)+dx):drag.start.frequency;
    band.gain=graph.gain(graph.y(instrumentEQGainDb(drag.start.gain))+dy);
  } else if (r==11) {
    // Smaller adjustments than on the plot, relative to the starting value.
    if (!c) band.frequency=std::clamp(int(drag.start.frequency)+dx*std::max(80,int(drag.start.frequency))/w,20,20000);
    else band.gain=std::clamp(int(drag.start.gain)+dx*24/w,-30,30);
  } else {
    auto b=panel.bounds(12,1);
    band.q=kEQQMin+scale(x-b.left,b.right-b.left,kEQQMax-kEQQMin);
  }
  // An inherited cut filter keeps its shape when only frequency or Q moves.
  if (band.shape==EQShape::off || ((band.shape==EQShape::lowCut || band.shape==EQShape::highCut) &&
      band.gain!=drag.start.gain))
    band.shape=batch.band==0 ? EQShape::lowShelf:batch.band==1 ? EQShape::bell:EQShape::highShelf;
  updateEQ();
  if (finish) eqContact={};
  return true;
}
