package com.paiheulevrai.choochootracker;

import java.io.*;
import java.util.Arrays;

public final class AudioImportCheck {
    public static void main(String[] args) throws Exception {
        byte[] input = new byte[32768*2+37];
        for (int i=0;i<input.length;i++) input[i]=(byte)i;
        ByteArrayOutputStream out=new ByteArrayOutputStream();
        AudioImport.copy(new ByteArrayInputStream(input),out,()->false);
        assert Arrays.equals(input,out.toByteArray());
        out.reset();
        try {
            AudioImport.copy(new ByteArrayInputStream(input),out,()->out.size()>0);
            throw new AssertionError("ignored cancellation");
        } catch (InterruptedIOException expected) { assert out.size()==32768; }
        out.reset();
        ByteArrayInputStream stream=new ByteArrayInputStream(input);
        try {
            AudioImport.copy(stream,out,()->stream.available()<input.length);
            throw new AssertionError("wrote cancelled read");
        } catch (InterruptedIOException expected) { assert out.size()==0; }
        for (InputStream bad : new InputStream[]{null,new ByteArrayInputStream(new byte[0])}) {
            try {
                AudioImport.copy(bad,out,()->false);
                throw new AssertionError("accepted empty source");
            } catch (IOException expected) { assert out.size()==0; }
        }
        try {
            AudioImport.copy(new ByteArrayInputStream(input),new OutputStream() {
                public void write(int value) throws IOException { throw new IOException("full"); }
            },()->false);
            throw new AssertionError("ignored write failure");
        } catch (IOException expected) { assert "full".equals(expected.getMessage()); }
        System.out.println("Audio import copy, cancellation and failure checks passed");
    }
}
