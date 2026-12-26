#pragma once
// Included in sampleMotion. The UI and player share exactly the same geometry.
// No arrays of beats. Index edges from the original anchor to avoid drift.
struct BeatGrid {
  U one=0, rate=0, milli=0, units=0, begin=0, end=0, limit=0, fixed=0;
  U count() const { return end-begin; }
  Wide frame(U i) const {
    return one+(Wide(i)*rate*15000*units+milli/2)/milli;
  }
  U lastAt(U frame) const {
    return U(((Wide(frame-one)+1)*milli-1-milli/2)/(Wide(rate)*15000*units));
  }
  Window cell(U i) const {
    if (i<begin || i>=end) return {};
    U first=U(frame(i));
    return {first,fixed ? first+fixed:U(std::min<Wide>(limit,frame(i+1)))};
  }
  Window choose(U anchor,Move m,U previous) const {
    if (!count()) return {};
    U near=anchor<=one ? begin:std::clamp(lastAt(anchor),begin,end-1);
    if (near+1<end && frame(near)+frame(near+1)<Wide(anchor)*2) ++near;
    U i=pick(begin,end-1,near,m);
    if (m.eachHit && m.mode==EvolveSettings::Scatter && previous==frame(i))
      i=another(begin,end-1,near,i,m);
    return cell(i);
  }
  static BeatGrid make(const InstrumentSample& s,const BeatSource& b,const StartPattern& cfg,
                       Window whole,U songBpm10) {
    if (!b.valid() || !whole.valid() || !cfg.grid || !cfg.valid() ||
        b.first<whole.first || b.first>=whole.last || s.sampleRate<8000 ||
        s.sampleRate>192000 || b.source!=onsetSource(s)) return {};
    auto area=search(whole,cfg);
    if (!area.valid() || b.first>=area.last) return {};
    BeatGrid g{b.first,s.sampleRate,b.milliBpm,cfg.grid};
    g.limit=area.last;
    if (area.first>g.one) g.begin=g.lastAt(area.first-1)+1;
    if (cfg.natural) {
      g.end=g.lastAt(area.last);
      // Small pulse estimation errors should not drop a complete final bar.
      // Never loosen manual selection/trim boundaries or read beyond EOF.
      if (area.last==s.frameCount && cfg.high==1000000 && g.frame(g.end)<area.last &&
          g.frame(g.end+1)-area.last<=g.rate/200) ++g.end;
    } else {
      g.fixed=duration(cfg.length,cfg.unit,songBpm10,g.rate,UINT32_MAX);
      if (!g.fixed || g.fixed>area.last-g.one) return {};
      g.end=g.lastAt(area.last-g.fixed)+1;
    }
    return g.end>g.begin ? g:BeatGrid{};
  }
};
