package com.paiheulevrai.choochootracker;

import java.io.IOException;
import java.io.InputStream;
import java.io.InterruptedIOException;
import java.io.OutputStream;
import java.util.function.BooleanSupplier;

final class AudioImport {
    // The native reader validates PCM format, chunk lengths, cue points and
    // the 64 MiB data limit. Preserve the WAV bytes, including extra chunks.
    static void copy(InputStream input, OutputStream output, BooleanSupplier cancelled) throws IOException {
        if (input == null || output == null) throw new IOException("Cannot open file");
        byte[] buffer = new byte[32768];
        long bytes = 0;
        while (!cancelled.getAsBoolean()) {
            int n = input.read(buffer);
            if (n < 0) {
                if (bytes == 0) throw new IOException("Empty audio");
                return;
            }
            if (cancelled.getAsBoolean()) break;
            output.write(buffer,0,n);
            bytes += n;
        }
        throw new InterruptedIOException("Import cancelled");
    }
}
