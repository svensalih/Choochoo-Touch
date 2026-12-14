package com.paiheulevrai.choochootracker;

public class WavTapCheck {
    public static void main(String[] args) {
        WavTap taps = new WavTap();
        Object kick = new Object(), hat = new Object();
        assert !taps.select(kick,0,300);
        assert !taps.select(hat,80,300);
        assert taps.select(hat,185,300);
        assert !taps.select(hat,240,300);
        assert !taps.select(hat,541,300);
        taps.reset();
        assert !taps.select(hat,600,300);
        assert taps.select(hat,900,300);
        System.out.println("WAV tap checks passed");
    }
}
