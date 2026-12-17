#pragma once

// Swing is stored as percent, plus 100 for pairs of eighth notes.
// This is the swing component only, before per-note timing and clamping.
constexpr int swingTicks(int swing,int row,int ticks) {
  const int group=swing>=150 ? 2:1;
  const int amount=swing%100;
  return amount>50 && amount<=75 && (row/group)%2 ?
    ((amount-50)*2*group*ticks+50)/100 : 0;
}
