// Standalone Preview 44 study. The first column of every comparison comes
// from the editor, with one available sound. No player or project writes.
#include "touch_suggest.h"
#include <cassert>
#include <cstdio>
#include <numeric>
#include <set>
#include <string>
using Plan=touch::RhythmSuggestions;
using Mask=StepMask;

static Mask grid(int n,int hits,int offset=0,int stride=1) {
  Mask out;
  for (int i=0;i<n;++i)
    if (evolveFill::Euclid::pulse(n,hits,offset,i)) out|=Mask::single(stride*i);
  return out;
}
static Mask hits(std::initializer_list<int> rows) {
  Mask out;
  for (int i:rows) out|=Mask::single(i-1);
  return out;
}
static int count(Mask m) {
  return __builtin_popcountll(m.bits[0])+__builtin_popcountll(m.bits[1]);
}
static std::string list(Mask m) {
  std::string out;
  for (int i=0;i<128;++i) if(m.has(i)) {
    if(!out.empty()) out+=",";
    out+=std::to_string(i+1);
  }
  return out;
}
static Mask even(int n,int add,Mask own={},Mask blocked={}) {
  Plan plan{};
  plan.end=plan.limit=n;
  plan.soundCount=1;
  plan.written=own;
  for (int i=0;i<n;++i) if (!own.has(i) && !blocked.has(i)) {
    ++plan.capacity;
    plan.available|=Mask::single(i);
  }
  assert(add>0 && add<=plan.capacity);
  plan.amount=add;
  plan.rebuild();
  auto result=plan.added();
  assert(count(result)==add);
  for(int i=0;i<n;++i) if (result.has(i)) assert(plan.freeAt(i));
  result|=own;
  return result;
}
// A strict, bar-anchored template adds only missing, writable hits.
// Extra original notes stay in place, even when outside the template.
static Mask overlay(int n,Mask target,Mask own,Mask blocked) {
  auto out=own;
  for(int i=0;i<n;++i)
    if(target.has(i) && !blocked.has(i)) out|=Mask::single(i);
  return out;
}

int main() {
  int trials=0,rotations=0;
  for(int n=1;n<=128;++n) for(int h=1;h<=n;++h) {
    auto base=grid(n,h);
    assert(base==even(n,h));
    ++trials;
    std::set<std::pair<uint64_t,uint64_t>> unique;
    for(int r=0;r<n;++r) {
      auto rotated=grid(n,h,r);
      unique.emplace(rotated.bits[0],rotated.bits[1]);
      assert(count(rotated)==h);
      for(int i=0;i<n;++i) assert(rotated.has((i+r)%n)==base.has(i));
      ++rotations;
    }
    assert(int(unique.size())==n/std::gcd(n,h));
  }
  printf("Preview 44 Even = Euclid R0 on empty spans: %d/%d (1..128)\n",trials,trials);
  printf("Rotations checked: %d. Distinct per (N,H) = N/gcd(N,H)\n",rotations);
  auto tresillo=grid(8,3,0,2);
  assert(tresillo==hits({1,7,13}));
  auto cinco=grid(8,5,6,2);
  assert(cinco==hits({1,5,7,11,13}));
  Mask groups;
  for(int i=0;i<16;++i)
    if(EvolveAccent::marked(EvolveSettings::AccentGroups,i)) groups|=Mask::single(i);
  assert(groups==tresillo && even(16,3)!=groups);
  printf("Evolve AccentGroups = Tresillo on eighth notes, positions %s\n",list(groups).c_str());

  struct Pattern { const char* name; int n; Mask target; };
  const Pattern patterns[]={
    {"Tresillo",16,tresillo},{"Cinquillo",16,cinco},
    {"Double",16,hits({1,4,7,10,13,15})},{"Offbeat",16,hits({3,7,11,15})},
    {"Backbeat",16,hits({5,13})},{"Four",16,hits({1,5,9,13})},
    {"Son32",32,hits({1,7,13,21,25})},{"Son23",32,hits({5,9,17,23,29})},
    {"Rumba32",32,hits({1,7,15,21,25})}
  };
  puts("Name | span | Even (same hit count) | anchored target | matching flat Euclid rotation (-1 if none)");
  for(auto p:patterns) {
    int k=count(p.target),rotation=-1;
    for(int r=0;r<p.n && rotation<0;++r)
      if(grid(p.n,k,r)==p.target) rotation=r;
    printf("%s | %d | %s | %s | %d\n",p.name,p.n,list(even(p.n,k)).c_str(),list(p.target).c_str(),rotation);
  }
  // Exhaustively place two original notes plus one X in a 16-step bar.
  // Partition by missing target hits (X), and existing hits outside the pattern.
  puts("Name | exact | extras only | missing only | both | one or more exact whole-step rotations | all");
  for(auto p:patterns) {
    if(p.n!=16) continue;
    int groups[4]={},feasible=0,total=0;
    for(int a=0;a<15;++a)for(int b=a+1;b<16;++b)for(int x=0;x<16;++x) {
      if(x==a || x==b) continue;
      auto own=hits({a+1,b+1}),blocked=hits({x+1});
      auto out=overlay(16,p.target,own,blocked);
      assert(out.has(a) && out.has(b) && !out.has(x));
      assert(out==overlay(16,p.target,out,blocked));
      int category=(!p.target.has(a) || !p.target.has(b))+2*p.target.has(x);
      assert((out==p.target)==(category==0));
      ++groups[category];++total;
      for(int r=0;r<16;++r) {
        auto fit=[&](int i){return p.target.has((i+16-r)%16);};
        if(fit(a)&&fit(b)&&!fit(x)){++feasible;break;}
      }
    }
    assert(total==1680);
    printf("%s | %d | %d | %d | %d | %d | %d\n",p.name,groups[0],groups[1],groups[2],groups[3],feasible,total);
  }
  // Real editor check with a locked rest. Even keeps the requested density.
  Mask own=hits({1}),blocked=hits({7});
  auto prior=even(16,2,own,blocked),fixed=overlay(16,tresillo,own,blocked);
  assert(fixed==hits({1,13}) && count(prior)==3);
  printf("Own 01, X07: Even +2 = %s. Strict Tresillo = %s\n",list(prior).c_str(),list(fixed).c_str());
}
