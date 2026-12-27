#!/usr/bin/env python3
"""Verify or explicitly publish ONE approved AMBR source revision. No checkout changes."""
import argparse
import os
import re
import subprocess
import sys
import tempfile

URL = "https://github.com/svensalih/Choochoo-Touch.git"
GRADLE = "tracker/platforms/android/app/build.gradle"
BASE = "1bbacdd9b363f10c9d0c041a4e5007c6a8b9db4e"
BASE_BRANCH = "codex/ambr-030-preview41-accent"
SENSITIVE = re.compile(
    r"(^|/)(\.env(\..*)?|id_(rsa|ed25519)|keystore\.properties|"
    r"[^/]*\.(jks|keystore|pfx|p12|pem|key|apk|aab))$", re.I
)


def git(*args, cwd=None):
    env = dict(os.environ, GIT_NO_REPLACE_OBJECTS="1", GIT_OPTIONAL_LOCKS="0")
    return subprocess.check_output(["git", *args], cwd=cwd, env=env, text=True).strip()


def target(commit):
    if not re.fullmatch(r"[a-f0-9]{40}", commit) or git("rev-parse", commit + "^{commit}") != commit:
        raise ValueError("Provide the complete approved commit ID.")
    gradle = git("show", commit + ":" + GRADLE)
    names = re.findall(r'^\s*versionName\s+"([^"]+)"\s*$', gradle, re.M)
    if len(names) != 1 or not re.fullmatch(r"\d+\.\d+\.\d+-preview\d+[a-z0-9]*", names[0]):
        raise ValueError("Expected one AMBR preview version.")
    if names[0] == "0.3.0-preview41":
        if commit != BASE:
            raise ValueError("Preview 41 is pinned to its original commit.")
        return BASE_BRANCH
    git("merge-base", "--is-ancestor", BASE, commit)
    return "ambr-backup/" + names[0]


def check_publication(commit):
    if git("rev-parse", "HEAD") != commit or git("status", "--porcelain", "--untracked-files=normal"):
        raise ValueError("Publish only the clean, reviewed HEAD of the release checkout.")
    # Check every introduced path, including removals and renames in intermediate commits.
    names = git("log", "-m", "--no-renames", "--format=", "--name-only", "-z", BASE + ".." + commit)
    if any(SENSITIVE.search(name) for name in names.split("\0")):
        raise ValueError("Review possible signing material, environment files or binaries in history.")


def create_once(url, ref, commit):
    # An empty expected value means Git must reject ANY existing destination,
    # even a fast-forward or a concurrent creation between lookup and push.
    git("push", "--no-follow-tags", "--recurse-submodules=no",
        "--force-with-lease=" + ref + ":", url, commit + ":" + ref)


def backup(commit, publish=False):
    branch = target(commit)
    ref = "refs/heads/" + branch
    if git("remote", "get-url", "--all", "origin") != URL or git("remote", "get-url", "--push", "--all", "origin") != URL:
        raise ValueError("Unexpected origin. Check fetch and push URLs.")
    found = git("ls-remote", "--refs", URL, ref)
    if found:
        if found.split() != [commit, ref]:
            raise ValueError("Version already points to a different commit. No changes made.")
    elif publish:
        check_publication(commit)
        create_once(URL, ref, commit)
    else:
        raise ValueError("No matching remote backup. Read-only check, nothing pushed.")

    tree = git("rev-parse", commit + "^{tree}")
    with tempfile.TemporaryDirectory(prefix="ambr-verify-") as path:
        git("clone", "--quiet", "--bare", "--no-local", "--depth=1",
            "--single-branch", "--no-tags", "--branch", branch, URL, path)
        git("fsck", "--strict", "--no-dangling", cwd=path)
        if git("rev-parse", "HEAD", "HEAD^{tree}", cwd=path).splitlines() != [commit, tree]:
            raise ValueError("Restored commit or tree differs from the original.")
    print("Verified", branch, commit, tree)
    print("https://github.com/svensalih/Choochoo-Touch/archive/" + commit + ".zip")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("commit", help="Full 40-character commit ID")
    parser.add_argument("--publish", action="store_true", help="Create a missing PUBLIC branch after approval")
    args = parser.parse_args()
    try:
        backup(args.commit, args.publish)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        sys.exit("Backup not verified: " + str(error))
