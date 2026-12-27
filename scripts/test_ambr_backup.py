"""Run with python3 -B scripts/test_ambr_backup.py. Uses only temporary local Git repos."""
import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import ambr_backup as b


class LocalGuard(unittest.TestCase):
    def test_pre_push(self):
        guard = Path(__file__).with_name("ambr-pre-push")
        zero = "0" * 40
        sha = "a" * 40
        new = "b" * 40
        def permits(branch, before, after, url=b.URL):
            change = f"HEAD {after} refs/heads/{branch} {before}\n"
            return subprocess.run(["sh", guard, "origin", url], input=change, text=True,
                                  capture_output=True).returncode == 0
        self.assertFalse(permits(b.BASE_BRANCH, b.BASE, zero))
        self.assertFalse(permits(b.BASE_BRANCH, b.BASE, sha))
        self.assertFalse(permits(b.BASE_BRANCH, zero, sha))
        self.assertTrue(permits(b.BASE_BRANCH, zero, b.BASE))
        self.assertTrue(permits("ambr-backup/v99", zero, sha))
        self.assertFalse(permits("ambr-backup/v99", sha, zero))
        self.assertFalse(permits("ambr-backup/v99", sha, new))
        self.assertTrue(permits("main", sha, new))
        self.assertTrue(permits("codex/ambr-030-preview42-connect-study", sha, new))
        self.assertTrue(permits(b.BASE_BRANCH, b.BASE, zero, "https://example.invalid/elsewhere.git"))


class PreviewArchive(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.addCleanup(os.chdir, Path.cwd())
        os.chdir(tmp.name)
        env = patch.dict(os.environ, GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM="1",
                         GIT_ALLOW_PROTOCOL="file", GIT_AUTHOR_NAME="AMBR test",
                         GIT_AUTHOR_EMAIL="test@example.invalid", GIT_COMMITTER_NAME="AMBR test",
                         GIT_COMMITTER_EMAIL="test@example.invalid")
        env.start()
        self.addCleanup(env.stop)
        for key in ("GIT_DIR", "GIT_WORK_TREE", "GIT_INDEX_FILE"):
            os.environ.pop(key, None)
        self.remote = Path("bare").resolve()
        b.git("init", "--quiet", "--bare", "--initial-branch=main", self.remote)
        b.git("init", "--quiet", "--initial-branch=work", "local")
        os.chdir("local")
        b.git("remote", "add", "origin", self.remote)
        self.base = self.commit("41")
        config = patch.multiple(b, BASE=self.base, URL=str(self.remote))
        config.start()
        self.addCleanup(config.stop)
        self.rev = self.commit("99a")
        self.branch = "refs/heads/ambr-backup/0.3.0-preview99a"

    def commit(self, suffix):
        path = Path(b.GRADLE)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text('versionName "0.3.0-preview' + suffix + '"\n')
        b.git("add", ".")
        b.git("commit", "-q", "--allow-empty", "-m", "Test")
        return b.git("rev-parse", "HEAD")

    def test_roundtrip_and_retry_without_touching_main(self):
        b.git("tag", "local-only")
        b.backup(self.rev, publish=True)
        b.backup(self.rev, publish=True)
        b.backup(self.rev)
        self.assertEqual(b.git("ls-remote", "--refs", "origin").split(), [self.rev, self.branch])

    def test_refuse_new_commit_for_same_version(self):
        b.backup(self.rev, publish=True)
        other = self.commit("99a")
        with self.assertRaisesRegex(ValueError, "different commit"):
            b.backup(other, publish=True)
        self.assertEqual(b.git("ls-remote", "--refs", "origin").split()[0], self.rev)

    def test_concurrent_creation_blocks_fast_forward(self):
        b.create_once(b.URL, self.branch, self.base)
        with self.assertRaises(subprocess.CalledProcessError):
            b.create_once(b.URL, self.branch, self.rev)
        self.assertEqual(b.git("ls-remote", "--refs", "origin").split()[0], self.base)

    def test_default_is_read_only(self):
        with self.assertRaisesRegex(ValueError, "Read-only"):
            b.backup(self.rev)
        self.assertFalse(b.git("ls-remote", "--refs", "origin"))

    def test_pinned_41_and_invalid_version(self):
        self.assertEqual(b.target(self.base), b.BASE_BRANCH)
        with self.assertRaisesRegex(ValueError, "pinned"):
            b.target(self.commit("41"))
        with self.assertRaisesRegex(ValueError, "preview version"):
            b.target(self.commit("../../main"))
        with self.assertRaises(ValueError):
            b.target("HEAD")

    def test_dirty_and_sensitive_history(self):
        Path("test.jks").write_text("dummy")
        with self.assertRaisesRegex(ValueError, "clean"):
            b.backup(self.rev, publish=True)
        self.commit("99a")
        Path("test.jks").unlink()
        with self.assertRaisesRegex(ValueError, "signing"):
            b.backup(self.commit("99b"), publish=True)
        self.assertFalse(b.git("ls-remote", "--refs", "origin"))

    def test_wrong_push_destination(self):
        b.git("remote", "set-url", "--push", "origin", str(self.remote.parent / "wrong"))
        with self.assertRaisesRegex(ValueError, "origin"):
            b.backup(self.rev, publish=True)
        self.assertFalse(b.git("ls-remote", "--refs", "origin"))

    def test_rules_avoid_main(self):
        rules = json.loads((Path(b.__file__).resolve().parents[1] / ".github/AMBR-backup-rules.json").read_text())
        self.assertEqual(rules["target"], "branch")
        self.assertEqual(rules["enforcement"], "active")
        self.assertEqual(rules["bypass_actors"], [])
        self.assertEqual(rules["conditions"]["ref_name"], {
            "include": ["refs/heads/" + b.BASE_BRANCH, "refs/heads/ambr-backup/*"], "exclude": []})
        self.assertEqual({r["type"] for r in rules["rules"]}, {"deletion", "non_fast_forward"})


if __name__ == "__main__":
    unittest.main()
