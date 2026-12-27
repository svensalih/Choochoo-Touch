#pragma once
#include "touch_song.h"
#include "phrase_evolve.h"

namespace touch {
// Save a draft directly, even if the original does not have Evolve enabled.
// Bind the copy to this occurrence only, preserving the length of the song.
inline UniqueResult saveEvolvedPhrase(Project& p,int song,int track,int bar,int source,
                                     const EvolveSettings& draft,const EvolveKey* key=nullptr,const SampleCut* captured=nullptr) {
  if (song<0 || song>=PROJECT_MAX_LENGTH || track<0 || track>=p.tracksCount ||
      track>=PROJECT_MAX_TRACKS || barValue(p,p.song[song][track],bar)!=source)
    return UniqueResult::unchanged;
  Phrase copy;
  const int transpose=barValue(p,p.song[song][track],bar,true);
  if (!renderFrozenPhrase(p,source,draft,copy,transpose,key,track,captured,song,bar)) return UniqueResult::unchanged;
  return makeUnique(p,song,track,bar,&copy);
}
}
