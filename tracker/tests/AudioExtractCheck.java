package com.paiheulevrai.choochootracker;
import java.nio.*;
import java.nio.charset.StandardCharsets;

public class AudioExtractCheck {
    public static void main(String[] args) {
        for (int channels : new int[]{1,2}) for (int rate : new int[]{44100,48000}) {
            int bytes=2*channels*rate;
            byte[] data=AudioExtract.header(bytes,rate,channels);
            ByteBuffer h=ByteBuffer.wrap(data).order(ByteOrder.LITTLE_ENDIAN);
            assert data.length==44;
            assert new String(data,0,4,StandardCharsets.US_ASCII).equals("RIFF");
            assert new String(data,8,8,StandardCharsets.US_ASCII).equals("WAVEfmt ");
            assert new String(data,36,4,StandardCharsets.US_ASCII).equals("data");
            assert h.getInt(4)==bytes+36 && h.getInt(40)==bytes;
            assert h.getShort(20)==1 && h.getShort(22)==channels;
            assert h.getInt(24)==rate && h.getInt(28)==bytes;
            assert h.getShort(32)==2*channels && h.getShort(34)==16;
        }
    }
}
