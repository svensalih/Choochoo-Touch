package com.paiheulevrai.choochootracker;

// SAF has no atomic replace. Keep the old document until the provider
// acknowledges the new name. Never delete a pre-existing recovery file.
final class ProjectReplace {
    interface Folder {
        boolean exists(String path);
        boolean moveToFreeName(String from, String to);
        void discard(String path);
    }

    static boolean project(String path) {
        return path.regionMatches(true, path.length()-4, ".cct", 0, 4);
    }

    static String recovery(String target) { return target + ".ambr-recovery.cct"; }

    static boolean commit(Folder folder, String temp, String target) {
        String old = recovery(target);
        boolean copy = temp.equals(target + ".new.tmp");
        if (!copy && !temp.equals(target + ".tmp")) return false;
        if (!folder.exists(temp)) return false;
        if (!folder.exists(target)) {
            if (!folder.exists(old)) return folder.moveToFreeName(temp, target);
            // Resume an interrupted swap before starting another. Otherwise
            // both names would be occupied and the next autosave would fail.
            if (copy || !folder.moveToFreeName(old, target)) return false;
        }
        if (copy || folder.exists(old) || !folder.moveToFreeName(target, old)) return false;
        if (!folder.moveToFreeName(temp, target)) {
            // If rollback also fails, reads can still use the recovery document.
            folder.moveToFreeName(old, target);
            return false;
        }
        folder.discard(old);
        return true;
    }
}
