package com.paiheulevrai.choochootracker;

import android.content.Context;
import android.media.*;
import android.net.Uri;
import java.io.*;
import java.nio.*;
import java.util.function.BooleanSupplier;

// Decode one selected document on the browser worker. No playback capture or network.
final class AudioExtract {
    static final int LIMIT = 64 * 1024 * 1024;

    static void decode(Context context, Uri uri, File file, BooleanSupplier cancelled) throws IOException {
        MediaExtractor source = new MediaExtractor();
        MediaCodec decoder = null;
        try (RandomAccessFile wav = new RandomAccessFile(file, "rw")) {
            source.setDataSource(context, uri, null);
            MediaFormat track = null;
            for (int i=0; i<source.getTrackCount(); i++) {
                MediaFormat candidate = source.getTrackFormat(i);
                String mime = candidate.getString(MediaFormat.KEY_MIME);
                if (mime != null && mime.startsWith("audio/")) {
                    source.selectTrack(i);
                    track = candidate;
                    break;
                }
            }
            if (track == null) throw new IOException("No audio track");
            decoder = MediaCodec.createDecoderByType(track.getString(MediaFormat.KEY_MIME));
            track.setInteger(MediaFormat.KEY_PCM_ENCODING, AudioFormat.ENCODING_PCM_16BIT);
            decoder.configure(track,null,null,0);
            decoder.start();
            MediaCodec.BufferInfo info = new MediaCodec.BufferInfo();
            wav.seek(44);
            int bytes=0, channels=0, rate=0, stalled=0;
            boolean eos=false;
            byte[] chunk=new byte[32768];
            while (true) {
                if (cancelled.getAsBoolean()) throw new InterruptedIOException();
                if (++stalled>500) throw new IOException("Decoder timed out");
                if (!eos) {
                    int in=decoder.dequeueInputBuffer(10000);
                    if (in>=0) {
                        ByteBuffer input=decoder.getInputBuffer(in);
                        input.clear();
                        int n=source.readSampleData(input,0);
                        eos=n<0;
                        if (!eos && (source.getSampleFlags() & MediaExtractor.SAMPLE_FLAG_ENCRYPTED)!=0)
                            throw new IOException("Protected track");
                        decoder.queueInputBuffer(in,0,Math.max(0,n),eos?0:source.getSampleTime(),
                            eos?MediaCodec.BUFFER_FLAG_END_OF_STREAM:0);
                        if (!eos) source.advance();
                        stalled=0;
                    }
                }
                int out=decoder.dequeueOutputBuffer(info,10000);
                if (out<0) continue;
                stalled=0;
                if (info.size>0 && (info.flags & MediaCodec.BUFFER_FLAG_CODEC_CONFIG)==0) {
                    MediaFormat format=decoder.getOutputFormat(out);
                    int r=format.getInteger(MediaFormat.KEY_SAMPLE_RATE);
                    int c=format.getInteger(MediaFormat.KEY_CHANNEL_COUNT);
                    if (c<1 || c>2 || r<8000 || r>192000 || (bytes>0 && (r!=rate || c!=channels)) ||
                        (format.containsKey(MediaFormat.KEY_PCM_ENCODING) &&
                         format.getInteger(MediaFormat.KEY_PCM_ENCODING)!=AudioFormat.ENCODING_PCM_16BIT))
                        throw new IOException("Need mono or stereo PCM16");
                    rate=r;
                    channels=c;
                    if (info.size>LIMIT-bytes) throw new IOException("Audio too long");
                    ByteBuffer pcm=decoder.getOutputBuffer(out);
                    pcm.limit(info.offset+info.size).position(info.offset);
                    while (pcm.hasRemaining()) {
                        int n=Math.min(chunk.length,pcm.remaining());
                        pcm.get(chunk,0,n);
                        wav.write(chunk,0,n);
                        bytes+=n;
                    }
                }
                decoder.releaseOutputBuffer(out,false);
                if ((info.flags & MediaCodec.BUFFER_FLAG_END_OF_STREAM)!=0) break;
            }
            if (bytes==0 || bytes%(channels*2)!=0) throw new IOException("Empty audio");
            wav.seek(0);
            wav.write(header(bytes,rate,channels));
        } finally {
            source.release();
            if (decoder!=null) decoder.release();
        }
    }

    static byte[] header(int bytes,int rate,int channels) {
        return ByteBuffer.allocate(44).order(ByteOrder.LITTLE_ENDIAN)
            .putInt(0x46464952).putInt(bytes+36).putInt(0x45564157).putInt(0x20746d66)
            .putInt(16).putShort((short)1).putShort((short)channels).putInt(rate)
            .putInt(rate*channels*2).putShort((short)(2*channels)).putShort((short)16)
            .putInt(0x61746164).putInt(bytes).array();
    }
}
