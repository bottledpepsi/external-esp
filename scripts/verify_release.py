#!/usr/bin/env python3
"""Checks a release zip the way a user receives it: unpack, compare SHA256SUMS.txt, start mcesp.exe --version without the toolchain on PATH.

Run on Windows: python scripts/verify_release.py <zip> --tag <tag>
"""
import argparse, hashlib, os, subprocess, sys, tempfile, zipfile


def fail(msg):
    sys.exit("verify_release: " + msg)


def run_exe(exe):
    root = os.environ.get("SystemRoot", r"C:\Windows")
    env = {"SystemRoot": root, "PATH": os.path.join(root, "System32") + os.pathsep + root, "TEMP": tempfile.gettempdir()}
    r = subprocess.run([exe, "--version"], cwd=os.path.dirname(exe), env=env, capture_output=True, text=True, timeout=60)
    if r.returncode != 0:
        fail("mcesp.exe --version exited with %d (a missing DLL shows up like this): %s%s" % (r.returncode, r.stdout, r.stderr))
    return r.stdout


def verify(zpath, tag, runner=run_exe):
    version = tag[1:] if tag.startswith("v") else tag
    with tempfile.TemporaryDirectory() as d:
        with zipfile.ZipFile(zpath) as z:
            z.extractall(d)
        top = os.listdir(d)
        if len(top) != 1:
            fail("expected one top-level folder, found %s" % top)
        root = os.path.join(d, top[0])
        with open(os.path.join(root, "SHA256SUMS.txt")) as fh:
            sums = [line.rstrip("\n").split("  ", 1) for line in fh]
        for digest, name in sums:
            with open(os.path.join(root, name), "rb") as fh:
                if hashlib.sha256(fh.read()).hexdigest() != digest:
                    fail("checksum mismatch: " + name)
        out = runner(os.path.join(root, "mcesp.exe"))
        # other lines (log output) may precede it: look for the line "mcesp <version> ..."
        if not any(line.split()[:2] == ["mcesp", version] for line in out.splitlines()):
            fail("mcesp.exe --version does not report %s (the tag); it printed:\n%s" % (version, out))
    print("verified %s: %d files, mcesp.exe %s starts" % (os.path.basename(zpath), len(sums), version))


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("zip")
    p.add_argument("--tag", required=True)
    a = p.parse_args()
    verify(a.zip, a.tag)
