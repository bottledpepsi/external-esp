#!/usr/bin/env python3
"""Assembles the release zip from an already built mcesp.exe and esp-agent.jar. docs/releasing.md.

The jar goes into the zip only if it is not embedded in the exe; libwinpthread-1.dll only if the exe imports it (--imports is the output of
`objdump -p mcesp.exe | grep 'DLL Name'`). The winpthreads license is required either way, because the code is in the binary or beside it.
"""
import argparse, hashlib, os, re, shutil, sys, zipfile

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def fail(msg):
    sys.exit("package_release: " + msg)


def read(path):
    try:
        with open(path, "rb") as fh:
            return fh.read()
    except OSError as e:
        fail("cannot read %s: %s" % (path, e.strerror))


def jar_version(jar):
    try:
        with zipfile.ZipFile(jar) as z:
            return z.read("mcradar/VERSION").decode("ascii").strip()
    except (KeyError, zipfile.BadZipFile) as e:
        fail("%s has no readable mcradar/VERSION (build it with agent/build.sh or build.bat): %s" % (jar, e))


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--exe", required=True)
    p.add_argument("--jar", required=True)
    p.add_argument("--imports", required=True, help="text file listing the DLLs the exe imports")
    p.add_argument("--dll", help="libwinpthread-1.dll (needed only if the exe imports it)")
    p.add_argument("--runtime-license", action="append", default=[], help="winpthreads license file from the toolchain (repeatable)")
    p.add_argument("--tag", help="git tag being released; must be <VERSION> or v<VERSION>")
    p.add_argument("--out", required=True, help="output folder")
    p.add_argument("--repo", default=REPO)
    a = p.parse_args(argv)

    version = read(os.path.join(a.repo, "VERSION")).decode("ascii").strip()
    if not re.fullmatch(r"\d+\.\d+\.\d+(-[0-9A-Za-z.]+)?", version):
        fail("bad VERSION %r" % version)
    if a.tag and a.tag not in (version, "v" + version):
        fail("tag %r does not match VERSION %s" % (a.tag, version))
    changelog = read(os.path.join(a.repo, "CHANGELOG.md")).decode("utf-8")
    if not re.search(r"^## \[%s\]" % re.escape(version), changelog, re.M):
        fail("CHANGELOG.md has no '## [%s]' section" % version)
    if a.tag and re.search(r"^## \[%s\].*not yet tagged" % re.escape(version), changelog, re.M):
        print("::warning::CHANGELOG.md still says '%s ... not yet tagged': put the release date there" % version)
    if jar_version(a.jar) != version:
        fail("the jar is version %s, VERSION is %s: rebuild the jar" % (jar_version(a.jar), version))
    exe = read(a.exe)
    if version.encode("ascii") not in exe:
        fail("the exe does not contain the version string %s: rebuild it" % version)
    imports = read(a.imports).decode("utf-8", "replace").lower()
    if "dll name" not in imports:
        fail("--imports lists no DLLs: expected the 'DLL Name:' lines of objdump -p")
    if "libstdc++" in imports or "libgcc_s" in imports:
        fail("the exe imports libstdc++/libgcc DLLs: link with -static-libgcc -static-libstdc++")
    need_dll = "libwinpthread-1.dll" in imports
    if need_dll and not a.dll:
        fail("the exe imports libwinpthread-1.dll: pass --dll")
    if not a.runtime_license:
        fail("pass --runtime-license with the toolchain's winpthreads license file")

    files = {"mcesp.exe": a.exe}
    jar = read(a.jar)
    embedded = jar in exe
    if not embedded:
        files["esp-agent.jar"] = a.jar
    if need_dll:
        files["libwinpthread-1.dll"] = a.dll
    for n in ("LICENSE", "README.md", "CHANGELOG.md", "THIRD_PARTY_NOTICES.md", "SECURITY.md", "CONTRIBUTING.md", "VERSION"):
        path = os.path.join(a.repo, n)
        if os.path.exists(path):
            files[n] = path
        elif n in ("LICENSE", "README.md", "CHANGELOG.md"):
            fail("missing " + n)
    docs = os.path.join(a.repo, "docs")
    for n in sorted(os.listdir(docs)):
        if n.endswith(".md"):
            files["docs/" + n] = os.path.join(docs, n)
    for lic in a.runtime_license:
        name = "licenses/winpthreads-" + os.path.basename(lic)
        if name in files:
            fail("two license files called " + os.path.basename(lic))
        files[name] = lic

    base = "external-esp-%s-windows-x64" % version
    os.makedirs(a.out, exist_ok=True)
    data = {n: read(src) for n, src in files.items()}
    sums = "".join("%s  %s\n" % (hashlib.sha256(data[n]).hexdigest(), n) for n in sorted(data))
    data["SHA256SUMS.txt"] = sums.encode("ascii")
    zpath = os.path.join(a.out, base + ".zip")
    with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED) as z:
        for n in sorted(data):
            z.writestr(base + "/" + n, data[n])
    digest = hashlib.sha256(read(zpath)).hexdigest()
    with open(zpath + ".sha256", "w", newline="\n") as fh:
        fh.write("%s  %s\n" % (digest, base + ".zip"))
    print("wrote %s (agent jar %s, libwinpthread %s)" % (zpath, "embedded" if embedded else "beside the exe", "DLL shipped" if need_dll else "linked statically"))
    return zpath


if __name__ == "__main__":
    main()
