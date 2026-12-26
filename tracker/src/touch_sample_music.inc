// One temporary editor for both entry points. Opening it never switches the
// underlying screen, so the active sample and the return to Phrase survive.
static source::Result musicDraft;
static bool musicFromSample, musicDetect, musicMinor;
static uint64_t musicRevision;
static char musicDigits[14];

static bool sampleMusicCurrent() {
  if (musicSlot<0 || !chipnomadState || !appHasProject() || cInstrument!=musicSlot ||
      currentScreen!=(musicFromSample ? &screenSampleSettings:&screenInstrument) ||
      recording() || musicRevision!=editHistoryRevision()) return false;
  const auto& inst=chipnomadState->project.instruments[musicSlot];
  return inst.type==InstrumentType::Sample && source::identity(inst.chip.sample)==musicDraft.data.source;
}
#include "touch_beat_marker.inc"

static void closeSampleMusic() {
  stopBeatPreview();
  musicSlot=-1;
  beatMarkerOpen=musicPad=musicDetect=false;
  touchInvalidate();
}
static int musicBeatMode=-1;
static void openSampleMusic(int beatMode) {
  const auto& s=chipnomadState->project.instruments[cInstrument].chip.sample;
  musicDraft=source::library.get(cInstrument,s);
  if (!musicDraft.data.source) { screenMessage(MESSAGE_TIME,"Check sample trim"); return; }
  silence();
  musicSlot=cInstrument;
  musicBeatMode=beatMode;
  musicFromSample=currentScreen==&screenSampleSettings;
  musicRevision=editHistoryRevision();
  beatMarkerOpen=musicPad=false;
  musicMinor=musicDraft.data.key>12;
  musicDetect=musicDraft.pulse==beat::Idle;
  touchInvalidate();
}
static void pollSampleMusic() {
  if (!chipnomadState || !appHasProject()) return;
  auto& p=chipnomadState->project;
  auto& lib=source::library;
  const bool ready=lib.poll(p);
  if (ready) {
    if (batchOpen && evolveMenu && evolvePanel.keyOpen && validBatch()) layoutEvolve();
    touchInvalidate();
  }
  if (musicSlot>=0) {
    if (!sampleMusicCurrent()) { closeSampleMusic(); return; }
    const auto& s=p.instruments[musicSlot].chip.sample;
    if (musicDetect) {
      auto value=lib.detected(musicSlot);
      if (value.data.source==musicDraft.data.source && value.pulse!=beat::Idle) {
        // Keep usable fields when a repeated scan only recovers one of them.
        if (!value.data.milliBpm) {
          value.data.first=musicDraft.data.first;
          value.data.milliBpm=musicDraft.data.milliBpm;
        }
        if (!value.data.key) value.data.key=musicDraft.data.key;
        musicDraft=value;
        musicMinor=value.data.key>12;
        musicDetect=false;
        touchInvalidate();
      } else lib.request(musicSlot,s,true);
    }
    return;
  }
  if (recording() || (currentScreen==&screenSampleSettings && chop.active() && !chop.choosingTool())) return;
  const bool pitch=batchOpen && evolveMenu && evolvePanel.keyOpen && validBatch();
  if (!pitch && (batchOpen || (currentScreen!=&screenInstrument &&
      currentScreen!=&screenPhrase && currentScreen!=&screenSampleSettings))) return;
  const int slot=pitch ? pitchSourceSlot():int(cInstrument);
  if (slot<0 || slot>=PROJECT_MAX_INSTRUMENTS) return;
  auto& inst=p.instruments[slot];
  if (inst.type==InstrumentType::Sample) lib.request(slot,inst.chip.sample);
}

static const char* sampleMusicLabel(bool compact) {
  const auto& s=chipnomadState->project.instruments[cInstrument].chip.sample;
  const auto v=source::library.get(cInstrument,s);
  const auto& m=v.data;
  if (!m.source) return "Check trim";
  if (v.pulse==beat::Idle) return "Analysing...";
  if (!m.key && !m.milliBpm) return compact ? "BPM\nKey":"BPM / Key";
  char bpm[24]="--",key[20]="--";
  static char buf[64];
  if (m.milliBpm) {
    const char* prefix=v.pulse==beat::Estimate ? "~":"";
    if (m.milliBpm%1000) snprintf(bpm,sizeof(bpm),"%s%.1f",prefix,m.milliBpm/1000.);
    else snprintf(bpm,sizeof(bpm),"%s%u",prefix,unsigned(m.milliBpm/1000));
  }
  if (m.key) snprintf(key,sizeof(key),"%s%s%s",v.saved ? "":"~",root::name((m.key-1)%12),
                      m.key>12 ? "m":"");
  snprintf(buf,sizeof(buf),compact ? "%s BPM\n%s":"%s BPM  %s",bpm,key);
  return buf;
}
static uint32_t musicBarsTempo(const InstrumentSample& s,int column) {
  const auto n=sampleLast(s)-sampleFirst(s);
  const auto bpm=(uint64_t(240000)*s.sampleRate*(1u<<column)+n/2)/n;
  return bpm>=3000 && bpm<=500000 ? uint32_t(bpm):0;
}
static const char* sampleMusicText(int r,int c) {
  const auto& s=chipnomadState->project.instruments[musicSlot].chip.sample;
  const auto& m=musicDraft.data;
  static char text[64];
  if (musicPad) {
    if (!r) return beatMarkerOpen ? "Beat 1   milliseconds":"Source BPM   3 - 500";
    if (r==3) return *musicDigits ? musicDigits:"_";
    if (r>=5 && r<=7) return number("%d",3*(r-5)+c+1);
    if (r==8) return !c ? ".":c==1 ? "0":"Erase";
    if (r==10) return c ? "Set":"Back";
    return "";
  }
  if (beatMarkerOpen) {
    switch (r) {
      case 0:
        if (!m.milliBpm) return "Beat 1   0.5 s preview";
        snprintf(text,sizeof(text),m.milliBpm%1000 ? "Beat 1   %.3f BPM":"Beat 1   %.0f BPM",m.milliBpm/1000.);
        return text;
      case 1:
        if (beatMarker.frame<beatMarker.view.first) return "< 1   Tap wave to move";
        if (beatMarker.frame>=beatMarker.view.last) return "Tap wave to move   1 >";
        return "Tap wave or drag 1";
      case 12:
        snprintf(text,sizeof(text),"%.2f ms from start",1000.*(beatMarker.frame-sampleFirst(s))/s.sampleRate);
        return text;
      case 13: return !c ? "To start":m.milliBpm ? "Hear beat 1":"Preview";
      case 14: return !c ? "Cancel":"Set";
      default: return "";
    }
  }
  switch(r) {
    case 0: return number("< Sample info   I%02d",musicSlot);
    case 1:
      if (musicDetect) return "Analysing...";
      if (musicDraft.saved) return "Saved in instrument";
      if (musicDraft.pulse==beat::Variable) return "Tempo varies";
      if (musicDraft.pulse==beat::Short) return "Too short for tempo";
      if (!m.milliBpm) return "No pulse - tap BPM";
      if (musicDraft.pulse==beat::Estimate) return "Estimate - check by ear";
      return "At original speed";
    case 2:
      if (!m.milliBpm) return "Set source BPM";
      snprintf(text,sizeof(text),"Source %.3f BPM",m.milliBpm/1000.);
      return text;
    case 3: return !c ? "Half":c==1 ? "Detect":"Double";
    case 4:
      snprintf(text,sizeof(text),"Beat 1   %.2f ms",1000.*(m.first-sampleFirst(s))/s.sampleRate);
      return text;
    case 5: return "Exact loop (4/4 bars)";
    case 6: return musicBarsTempo(s,c) ? number("%d",1<<c):"--";
    case 7:
      if (!m.key) return "Sample Key   --";
      snprintf(text,sizeof(text),"Sample Key  %s%s %s",musicDraft.tonality==music::State::uncertain ? "~":"",
               root::name((m.key-1)%12),musicMinor ? "Minor":"Major");
      return text;
    case 8: case 9: return root::name((r-8)*6+c);
    case 10: return c==0 ? "Major":c==1 ? "Minor":"Clear key";
    case 11:
      if (!m.milliBpm) return "4 beats per bar";
      snprintf(text,sizeof(text),"Trim  %.2f bars (4/4)",
               double(sampleLast(s)-sampleFirst(s))*m.milliBpm/(240000.*s.sampleRate));
      return text;
    case 12: return !c ? "Preview":m.milliBpm ? "Hear beat 1":"";
    case 13: return "Song stays unchanged";
    case 14: return !c ? "Cancel":musicDetect ? "":"Apply";
  }
  return "";
}
static bool sampleMusicFocus(int row,int c) {
  const auto& m=musicDraft.data;
  if (musicPad || beatMarkerOpen) return false;
  if (row==8 || row==9) return m.key && int((m.key-1)%12)==(row-8)*6+c;
  return row==10 && c==int(musicMinor);
}
static void sampleMusicTap(int r,int c) {
  auto& s=chipnomadState->project.instruments[musicSlot].chip.sample;
  auto& m=musicDraft.data;
  touchInvalidate();
  stopBeatPreview();
  if (musicPad) {
    const auto n=std::strlen(musicDigits);
    if (!r || (r==10 && !c)) musicPad=false;
    else if (r==10 && c) {
      double value=std::strtod(musicDigits,nullptr);
      if (!n || !std::strcmp(musicDigits,".")) return;
      if (beatMarkerOpen) {
        double frames=value*s.sampleRate/1000.;
        if (frames>=sampleLast(s)-sampleFirst(s)) { screenMessage(MESSAGE_TIME,"Outside trim"); return; }
        beatMarker.place(s,sampleFirst(s)+uint32_t(std::llround(frames)));
        musicPad=false;
        hearFirstBeat(s,beatMarker.frame);
        return;
      } else {
        if (value<3 || value>500) { screenMessage(MESSAGE_TIME,"Use 3 - 500 BPM"); return; }
        m.milliBpm=uint32_t(std::llround(value*1000));
        musicDraft.pulse=beat::Manual;
      }
      musicPad=musicDraft.saved=false;
    } else if (r==8 && c==2) { if (n) musicDigits[n-1]=0; }
    else if (r>=5 && r<=8 && n+1<sizeof(musicDigits)) {
      char ch=r==8 ? (c ? '0':'.'):char('1'+(r-5)*3+c);
      if (ch=='.' && std::strchr(musicDigits,'.')) return;
      musicDigits[n]=ch; musicDigits[n+1]=0;
    }
    return;
  }
  if (beatMarkerOpen) {
    if (r==12) {
      musicPad=true;
      musicDigits[0]=0;
    } else if (r==13) {
      beatMarker.place(s,c ? beatMarker.frame:sampleFirst(s));
      hearFirstBeat(s,beatMarker.frame);
    } else if (r==14) {
      if (c && m.first!=beatMarker.frame) {
        m.first=beatMarker.frame;
        musicDraft.saved=false;
      }
      beatMarkerOpen=false;
    }
    return;
  }
  if (!r || (r==14 && !c)) { closeSampleMusic(); return; }
  if (r==12) {
    if (c && m.milliBpm) hearFirstBeat(s,m.first);
    else previewBeat(s);
    return;
  }
  if (musicDetect) return;
  if (r==14) {
    if (!m.milliBpm && (musicBeatMode>=0 || (!m.key && m.first!=sampleFirst(s)))) {
      screenMessage(MESSAGE_TIME,"Tap BPM to set tempo");
      return;
    }
    const SampleMusic next=m.valid() ? m:SampleMusic{};
    if (s.music.source!=next.source || s.music.first!=next.first ||
        s.music.milliBpm!=next.milliBpm || s.music.key!=next.key) {
      s.music=next;
      projectModified=1;
    }
    closeSampleMusic();
    if (musicBeatMode>=0 && chop.choosingTool())
      chop.startBeat(s,source::library.get(cInstrument,s),musicBeatMode);
    return;
  }
  if (r==4) {
    beatMarker={};
    beatMarker.frame=m.first;
    beatMarker.view=regionOf(s);
    beatMarkerOpen=true;
    return;
  }
  if (r==2) {
    musicPad=true;
    musicDigits[0]=0;
    return;
  }
  if (r==3 && c==1) {
    source::library.retry(musicSlot);
    musicDetect=true;
    return;
  }
  if (r==3 || r==6) {
    auto bpm=r==6 ? musicBarsTempo(s,c):c ? m.milliBpm*2:(m.milliBpm+1)/2;
    if (bpm<3000 || bpm>500000) { screenMessage(MESSAGE_TIME,"Use 3 - 500 BPM"); return; }
    m.milliBpm=bpm;
    if (r==6) m.first=sampleFirst(s);
    musicDraft.pulse=beat::Manual;
  } else if (r==8 || r==9) {
    m.key=1+c+6*(r-8)+(musicMinor ? 12:0);
    musicDraft.tonality=music::State::suggest;
  } else if (r==10) {
    if (c==2) m.key=0;
    else {
      musicMinor=c;
      if (m.key) m.key=1+(m.key-1)%12+12*c;
    }
    musicDraft.tonality=music::State::suggest;
  } else return;
  musicDraft.saved=false;
}
