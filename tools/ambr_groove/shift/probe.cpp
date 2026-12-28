// Preview 46 feasibility study. Only reads editor code, no project or audio writes.
#include "touch_suggest.h"
#include <cassert>
#include <cstdio>
#include <numeric>
#include <set>
#include <string>
using Plan=touch::RhythmSuggestions;
using Grid=unsigned; // bit 0 is Phrase row 01
constexpr Grid all=65535;
static int count(Grid bits) { return __builtin_popcount(bits); }
static std::string list(Grid bits) {
  std::string s;
  for (int i=0;i<16;++i) if (bits>>i&1) {
    if (!s.empty()) s+=",";
    s+=std::to_string(i+1);
  }
  return s;
}
static Grid shifted(Grid bits,int by) {
  int n=(by%16+16)%16;
  return ((bits<<n)|(bits>>(16-n)))&all;
}
static Grid figure(int id) {
  Grid target=0;
  for (int row:Plan::figures[id].rows) if (row) target|=1u<<(row-1);
  return target;
}
static Grid euclid(int slots,int k) {
  assert((slots==4 || slots==8 || slots==16) && k>=1 && k<=slots);
  Grid target=0;
  for(int i=0;i<slots;i++) if(evolveFill::Euclid::pulse(slots,k,0,i))
    target|=1u<<(i*(16/slots));
  return target;
}
static Grid added(Grid target,Grid selected,Grid own,Grid blocked) {
  return target & selected & ~(own|blocked);
}
static Grid mask(StepMask m) { assert(!m.bits[1] && m.bits[0]<=all);return Grid(m.bits[0]); }
static Plan draft(Grid selected,Grid own,Grid blocked) {
  Plan p{};
  p.end=p.limit=16;p.soundCount=1;
  p.written=StepMask(own&selected);
  p.available=StepMask(selected&~(own|blocked));
  p.capacity=count(mask(p.available));return p;
}
// Shortest circular distance between consecutive triggers on one repeating track.
static int gap(Grid bits) {
  for(int i=1;i<=16;i++) if(bits&shifted(bits,i)) return i;
  return 17;
}
int main(int argc,char**) {
  bool vectors=argc>1;
  int tries=0,placements=0,partial=0,invariant=0,slotOnly=0,exact=0,withShift=0;
  std::set<Grid> seen;
  for(int n:{16,8,4}) {
    std::set<Grid> offsets,gridOnly;
    int before=int(seen.size());
    for(int k=1;k<=n;k++) {
      Grid base=euclid(n,k);
      // Independent ceiling formula pins AMBR's downbeat convention.
      Grid expected=0;
      for(int j=0;j<k;j++) expected|=1u<<(((j*n+k-1)/k)*(16/n));
      assert(base==expected);
      if (n==16) {
        Plan even=draft(all,0,0); even.amount=k; even.rebuild();
        assert(mask(even.added())==base);
      }
      std::set<Grid> unique;
      for(int s=0;s<16;s++) {
        Grid target=shifted(base,s);
        Plan app=draft(all,0,0);
        app.fixed=true;app.style=Plan::Euclidean;
        app.grid=n;app.hits=k;app.shift=s>8?s-16:s;
        app.rebuild();
        assert(mask(app.added())==target);
        if(vectors) std::printf("%d %d %d %u\n",n,k,s,target);
        assert(count(target)==k && shifted(target,-s)==base && shifted(base,s-16)==target);
        if (!(s%(16/n))) {
          Grid ref=0;
          for(int i=0;i<n;++i) if(evolveFill::Euclid::pulse(n,k,s/(16/n),i)) ref|=1u<<(i*(16/n));
          assert(ref==target);
          gridOnly.insert(target);
        }
        seen.insert(target); offsets.insert(target); unique.insert(target);
        ++tries;
        for(int a=0;a<15;a++) for(int b=a+1;b<16;b++) for(int x=0;x<16;x++) {
          if(x==a || x==b) continue;
          Grid own=(1u<<a)|(1u<<b), rest=1u<<x;
          Grid plus=added(target,all,own,rest);
          app.available=StepMask(all^own);app.excluded=StepMask(rest);
          app.rebuild();
          assert(mask(app.added())==plus);
          assert(!(plus&(own|rest)) && (plus|own)==((target&~rest)|own));
          assert(!added(target,all,own|plus,rest));
          ++placements;
        }
        for(int from=0;from<16;from++) for(int to=from;to<16;to++) {
          Grid selected=((2u<<to)-1)^((1u<<from)-1);
          Grid result=added(target,selected,0,0);
          app.available=StepMask(selected);app.excluded={};
          app.rebuild();
          assert(mask(app.added())==result);
          for(int i=0;i<16;i++)
            assert(bool(result>>i&1)==(i>=from && i<=to && bool(base>>((16+i-s)%16)&1)));
          ++partial;
        }
      }
      assert(int(unique.size())==16/std::gcd(n,k));
    }
    if(!vectors) std::printf("1/%d: step shifts %zu, slot shifts %zu, new vs finer grids %d\n",
                             n,offsets.size(),gridOnly.size(),int(seen.size())-before);
  }
  if(vectors) return 0;
  for(int k=1;k<=8;k++) if(euclid(8,k)==euclid(16,k)) invariant++;
  std::printf("Euclidean settings %d, unique %zu, pair + X %d, spans %d, grid ties %d/8 at shift 0\n",
              tries,seen.size(),placements,partial,invariant);
  for(int n:{16,8,4}) for(int k:{3,4,5}) if(k<=n)
    std::printf("Hits %d, Grid 1/%d: %s, shortest gap %d\n",k,n,list(euclid(n,k)).c_str(),gap(euclid(n,k)));
  // Compare strict Shift 0 to actual fixed Pattern editor, also for protected steps.
  int compared=0;
  for(int a=0;a<15;a++) for(int b=a+1;b<16;b++) for(int x=0;x<16;x++) {
    if(x==a || x==b) continue;
    Grid own=(1u<<a)|(1u<<b), rest=1u<<x;
    Plan p=draft(all,own,0);
    p.fixed=true;p.toggleRest(x);
    for(int f=0;f<Plan::Euclidean-Plan::Offbeat;f++) {
      p.style=Plan::Offbeat+f;
      assert(mask(p.added())==added(figure(f),all,own,rest));++compared;
    }
    // A precise fit means no extras, every target hit present and X silent.
    bool any=false,slot=false;
    for(int s=0;s<16;s++) {
      Grid m=shifted(euclid(8,3),s);
      if ((own|added(m,all,own,rest))==m) {
        any=true;slot|=(s%2==0);exact+=s==0;
      }
    }
    slotOnly+=slot;withShift+=any;
  }
  assert(figure(2)==euclid(8,3));
  assert(figure(3)==shifted(euclid(8,5),-4));
  assert(!seen.count(figure(4)));
  std::printf("Preview 45 masks checked %d. Tresillo exact of 1680: fixed %d, slot shift %d, step shift %d\n",
              compared,exact,slotOnly,withShift);
  for(int f=0;f<Plan::Euclidean-Plan::Offbeat;f++) {
    std::set<Grid> rotations;
    for(int s=0;s<16;s++) rotations.insert(shifted(figure(f),s));
    std::printf("%s: %zu distinct rotations, Euclidean equivalent %s\n",Plan::figures[f].name,
                rotations.size(),seen.count(figure(f))?"yes":"no");
  }
  Plan even=draft(all,1,1u<<6);even.amount=2;even.rebuild();
  std::printf("Own 01, X07: Even +2 %s, E(3,8) %s\n",list(1|mask(even.added())).c_str(),
              list(1|added(euclid(8,3),all,1,1u<<6)).c_str());
  assert(shifted(euclid(8,3),-1)==((1u<<15)|(1u<<5)|(1u<<11)));
  // Nominal windows only. No claim about actual voice release or CPU performance.
  Plan tail=draft(all,0,0);tail.fixed=true;tail.style=Plan::Tresillo;tail.rebuild();
  assert(!tail.tailRisk && mask(tail.added())==euclid(8,3));
  tail.sounds[0].tail=800/187.5;
  tail.checkTails();
  assert(tail.tailRisk && tail.tailFrom==13 && tail.tailTo==1);
  std::printf("Empty + Tresillo with 800 ms: Preview 46 Tail risk %d. At 80 BPM, 800 ms vs loop gap %.1f ms at 1/8, %.1f ms at 1/16\n",
    int(tail.tailRisk),gap(euclid(8,3))*187.5,gap(euclid(16,3))*187.5);
  tail.sounds[0].tail=1;
  tail.tails[12]=800/187.5;tail.available=StepMask(all^(1u<<12));tail.rebuild();
  assert(tail.tailRisk);
  std::puts("Existing row 13 at 800 ms into new 01: current Tail risk yes");
}
