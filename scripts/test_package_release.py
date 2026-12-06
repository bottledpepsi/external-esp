#!/usr/bin/env python3
"""Tests package_release.py with stand-in files (no real exe is needed). Run: python3 scripts/test_package_release.py"""
import hashlib, os, sys, tempfile, unittest, zipfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import package_release as pr
import verify_release as vr


class PackageTest(unittest.TestCase):
    def setUp(self):
        self.t = tempfile.TemporaryDirectory()
        self.d = self.t.name
        self.put("repo/VERSION", b"1.2.3\n")
        self.put("repo/CHANGELOG.md", b"## [1.2.3] - 2026-01-01\n")
        self.put("repo/LICENSE", b"license")
        self.put("repo/README.md", b"readme")
        self.put("repo/docs/a.md", b"doc")
        with zipfile.ZipFile(self.path("a.jar"), "w") as z:
            z.writestr("mcradar/VERSION", "1.2.3\n")
        self.jar = pr.read(self.path("a.jar"))
        self.put("embedded.exe", b"MZ 1.2.3 " + self.jar)
        self.put("bare.exe", b"MZ 1.2.3")
        self.put("static.txt", b"DLL Name: KERNEL32.dll\n")
        self.put("dyn.txt", b"DLL Name: libwinpthread-1.dll\n")
        self.put("cxx.txt", b"DLL Name: libstdc++-6.dll\n")
        self.put("COPYING", b"winpthreads license")
        self.put("libwinpthread-1.dll", b"dll")

    def tearDown(self):
        self.t.cleanup()

    def path(self, n):
        return os.path.join(self.d, n)

    def put(self, n, b):
        os.makedirs(os.path.dirname(self.path(n)), exist_ok=True)
        with open(self.path(n), "wb") as fh:
            fh.write(b)

    def run_it(self, exe="embedded.exe", imports="static.txt", extra=(), lic=True):
        args = ["--repo", self.path("repo"), "--exe", self.path(exe), "--jar", self.path("a.jar"), "--imports", self.path(imports), "--out", self.path("out")]
        if lic:
            args += ["--runtime-license", self.path("COPYING")]
        return pr.main(args + list(extra))

    def names(self, z):
        with zipfile.ZipFile(z) as f:
            return {n.split("/", 1)[1] for n in f.namelist()}

    def test_embedded_static(self):
        z = self.run_it(extra=["--tag", "v1.2.3"])
        n = self.names(z)
        self.assertTrue({"mcesp.exe", "LICENSE", "README.md", "CHANGELOG.md", "SHA256SUMS.txt", "docs/a.md", "licenses/winpthreads-COPYING"} <= n)
        self.assertNotIn("esp-agent.jar", n)
        self.assertNotIn("libwinpthread-1.dll", n)
        with zipfile.ZipFile(z) as f:
            root = f.namelist()[0].split("/")[0]
            for line in f.read(root + "/SHA256SUMS.txt").decode().splitlines():
                digest, name = line.split("  ")
                self.assertEqual(digest, hashlib.sha256(f.read(root + "/" + name)).hexdigest())
        self.assertTrue(pr.read(z + ".sha256").startswith(hashlib.sha256(pr.read(z)).hexdigest().encode()))

    def test_jar_and_dll_when_needed(self):
        z = self.run_it(exe="bare.exe", imports="dyn.txt", extra=["--dll", self.path("libwinpthread-1.dll")])
        self.assertTrue({"esp-agent.jar", "libwinpthread-1.dll"} <= self.names(z))

    def test_refusals(self):
        self.put("old.exe", b"MZ 0.0.1")
        for kwargs in ({"imports": "dyn.txt"}, {"imports": "cxx.txt"}, {"exe": "old.exe"}, {"lic": False}, {"extra": ["--tag", "v9.9.9"]}):
            with self.subTest(kwargs=kwargs), self.assertRaises(SystemExit):
                self.run_it(**kwargs)
        self.put("repo/VERSION", b"1.2.4\n")
        with self.assertRaises(SystemExit):
            self.run_it()

    def test_tag_without_v_and_undated_changelog(self):
        self.put("repo/CHANGELOG.md", b"## [1.2.3] - not yet tagged\n")
        self.assertTrue(os.path.exists(self.run_it(extra=["--tag", "1.2.3"])))

    def test_verify(self):
        z = self.run_it()
        seen = []
        def runner(exe):
            seen.append(os.path.basename(exe))
            return "mcesp 1.2.3 (build abc)\n"
        vr.verify(z, "v1.2.3", runner)
        self.assertEqual(seen, ["mcesp.exe"])
        for tag, out in (("1.2.4", "mcesp 1.2.3\n"), ("1.2.3", "mcesp 1.2.30\n")):
            with self.assertRaises(SystemExit):
                vr.verify(z, tag, lambda exe: out)
        with zipfile.ZipFile(z) as src, zipfile.ZipFile(self.path("bad.zip"), "w") as dst:
            for n in src.namelist():
                dst.writestr(n, b"changed" if n.endswith("/mcesp.exe") else src.read(n))
        with self.assertRaises(SystemExit):
            vr.verify(self.path("bad.zip"), "1.2.3", runner)

    def test_verify_with_log_lines_before_the_version(self):
        # what the real exe printed on the Windows runner: the logger's session banner comes first
        out = ("03:03:50.272 [INFO ] [esp] ===========================================\n"
               "03:03:50.273 [INFO ] [esp] external-esp (C++)  session started  2026-12-06 03:03:50\n"
               "03:03:50.273 [INFO ] [esp] ===========================================\n"
               "mcesp 1.2.3 (build 1.2.3)\n")
        vr.verify(self.run_it(), "1.2.3", lambda exe: out)

    def test_missing_file_is_named(self):
        os.remove(self.path("repo/CHANGELOG.md"))
        with self.assertRaises(SystemExit) as c:
            self.run_it()
        self.assertIn("CHANGELOG.md", str(c.exception))


if __name__ == "__main__":
    unittest.main()
