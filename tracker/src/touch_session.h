#pragma once

enum class RecordState : int { idle, armed, recording, complete };

// Slot numbers can be reused after deletion. Forget the finished session
// without deleting the WAV or touching active recording/armed sessions.
inline void resetCompletedTake(RecordState& state,int previous,int next,
                               bool hasFrames,char* path) {
  if (state==RecordState::complete && (previous!=next || !hasFrames)) {
    state=RecordState::idle;
    path[0]=0;
  }
}
