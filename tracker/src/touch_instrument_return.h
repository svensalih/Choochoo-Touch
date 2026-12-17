#pragma once
namespace touch {
struct InstrumentReturn {
  int row=-1,phrase=-1,track=-1,song=-1,bar=-1,top=0;
  bool matches(int t,int s,int b,int ph) const {
    return row>=0 && row<16 && phrase>=0 && track==t && song==s && bar==b && phrase==ph;
  }
};
}
