#pragma once
#include <chrono>
#include <cstdio>

namespace touch {
// Display-only. Neither the hint lifetime nor a shared marker is project data.
struct PhraseContext {
  using Clock=std::chrono::steady_clock;
  bool explained=false;
  int owner=-1;
  const char* hint=nullptr;
  Clock::time_point until{};
  char text[96]{};

  bool expire(Clock::time_point now) {
    if (!hint || now<until) return false;
    hint=nullptr;
    return true;
  }
  void cleared(int id,bool hasFX,Clock::time_point now) {
    owner=id;
    hint=hasFX ? "Note cleared - FX kept":"Note cleared";
    until=now+std::chrono::seconds(2);
  }
  const char* label(const char* track,int chain,int phrase,int sample,bool shared,
                    bool idle,Clock::time_point now,int cycle=0) {
    expire(now);
    if (!idle || owner!=phrase) hint=nullptr;
    if (shared && idle && !explained && !hint) {
      explained=true;
      owner=phrase;
      hint="* Shared - Make unique in Chain";
      until=now+std::chrono::seconds(5);
    }
    char sound[20]={};
    if (cycle) std::snprintf(sound,sizeof(sound),"  Cycle %d",cycle);
    else if (sample>=0) std::snprintf(sound,sizeof(sound),"  Sample %02d",sample);
    std::snprintf(text,sizeof(text),"%s  Ch %d  Ph %d%s%s%s%s",track,chain,phrase,
                  shared ? "*":"",sound,hint ? "\n":"",hint ? hint:"");
    return text;
  }
};
}
