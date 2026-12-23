package com.paiheulevrai.choochootracker;

import java.util.HashMap;

public final class ProjectReplaceCheck {
    private static final String dest = "projects/song.cct";
    private static final String temp = dest + ".tmp";
    private static final String old = ProjectReplace.recovery(dest);

    static final class Fake implements ProjectReplace.Folder {
        final HashMap<String,String> data = new HashMap<>();
        boolean refusePark, refuseCommit, refuseRollback, refuseDelete;
        Fake() {
            data.put(dest,"original");
            data.put(temp,"edited");
        }
        public boolean exists(String path) { return data.containsKey(path); }
        public boolean moveToFreeName(String from,String to) {
            if (!exists(from) || exists(to)) return false;
            if (from.equals(dest) && refusePark || from.equals(temp) && refuseCommit ||
                from.equals(old) && refuseRollback) return false;
            data.put(to,data.remove(from));
            return true;
        }
        public void discard(String path) {
            assert exists(dest) && !exists(temp) && path.equals(old);
            if (!refuseDelete) data.remove(path);
        }
    }

    public static void main(String[] args) {
        assert ProjectReplace.project("autosave.cct");
        assert ProjectReplace.project("song.CCT.bak.CCT");
        assert !ProjectReplace.project("a");
        for (int mask=0;mask<16;mask++) {
            Fake f = new Fake();
            f.refusePark = (mask & 1)!=0;
            f.refuseCommit = (mask & 2)!=0;
            f.refuseRollback = (mask & 4)!=0;
            f.refuseDelete = (mask & 8)!=0;
            boolean ok = ProjectReplace.commit(f,temp,dest);
            assert ok == (!f.refusePark && !f.refuseCommit);
            f.data.remove(temp); // native failure cleanup
            if (ok) {
                assert "edited".equals(f.data.get(dest));
                assert f.exists(old)==f.refuseDelete;
            } else {
                assert "original".equals(f.data.get(f.exists(dest) ? dest : old));
            }
        }
        Fake f = new Fake();
        f.data.put(old,"keep");
        assert !ProjectReplace.commit(f,temp,dest);
        assert "keep".equals(f.data.get(old)) && "original".equals(f.data.get(dest));
        String copy = dest + ".new.tmp";
        f.data.put(copy,"copy");
        assert !ProjectReplace.commit(f,copy,dest);
        f.data.remove(dest);
        assert !ProjectReplace.commit(f,copy,dest);
        assert ProjectReplace.commit(f,temp,dest);
        assert "edited".equals(f.data.get(dest)) && !f.exists(old);
        f.data.put(temp,"next");
        assert ProjectReplace.commit(f,temp,dest);
        assert "next".equals(f.data.get(dest));
        f.data.remove(dest);
        assert ProjectReplace.commit(f,copy,dest);
        assert "copy".equals(f.data.get(dest));
        System.out.println("Project replacement checks passed (simulated provider)");
    }
}
