package com.paiheulevrai.choochootracker;

// Keep the tap independent of playback, including very short one-shots.
final class WavTap {
    private Object last;
    private long time;

    boolean select(Object row, long now, int timeout) {
        boolean load = row == last && now - time <= timeout;
        last = load ? null : row;
        time = now;
        return load;
    }

    void reset() { last = null; }
}
