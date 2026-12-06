# Releasing

1. In `CHANGELOG.md` give the section of the new version a date (it must not say "not yet tagged") and put the version in `VERSION`.
2. Commit, let CI pass, then either `git tag vX.Y.Z && git push origin vX.Y.Z`, or create a release on GitHub with a **new** tag
   `X.Y.Z` or `vX.Y.Z` on that commit.

The Release workflow builds, tests, zips, checks the zip on a Windows runner (`scripts/verify_release.py`) and attaches the zip and its
`.sha256` to the release. It runs the workflow file **of the tagged commit**, so a tag made before a workflow change does not get it.
A release saved as a draft has no tag yet and starts nothing until it is published.

`scripts/package_release.py` builds `external-esp-X.Y.Z-windows-x64.zip` and its `.sha256` from a built exe and jar. The zip holds
`mcesp.exe`, `LICENSE`, `README.md`, `CHANGELOG.md`, the other top-level documents and `docs/`, the winpthreads license under
`licenses/`, and `SHA256SUMS.txt` for every file. `esp-agent.jar` is included only if it is not embedded in the exe, and
`libwinpthread-1.dll` only if the exe imports it (the default build links it statically).

The script warns about an undated changelog section. It refuses: a tag that is not `VERSION` or `v` + `VERSION`, a missing changelog section, a jar or exe of another version, and an
exe that imports the libstdc++ or libgcc DLLs.

**Exe and jar** always come from the same version; the overlay refuses a different one (docs/wire-format.md). Source for a GPL binary release
is the tagged commit, which GitHub attaches to the release as source archives.
