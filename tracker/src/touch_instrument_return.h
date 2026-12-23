#pragma once
namespace touch {
struct InstrumentReturn {
  int row=-1,phrase=-1,track=-1,song=-1,bar=-1,top=0;
  bool fromNote=false;
  bool matches(int t,int s,int b,int ph) const {
    return row>=0 && row<128 && phrase>=-1 && t>=0 && s>=0 && b>=0 && track==t && song==s && bar==b && phrase==ph;
  }
};

// Never restore a cursor from another arrangement position or a replaced phrase.
struct TrackCursor {
  int song=-1,chain=-1,bar=0,phrase=-1,step=0,top=0,field=0;
  bool matches(int s,int c,int ph) const {
    return song>=0 && song==s && chain==c && phrase==ph;
  }
};
}
