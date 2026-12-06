# Audit, 2026-12-06 (version 0.1.0, before tagging)

## How this audit was done, and its limits
The repository was surveyed by area; the code behind the changed behaviour and the documents was read. It is **not** a line-by-line
review of every file: `Gfx.cpp`, most of `EspOverlay.cpp`, `ConfigUi.cpp`, `SkinCache.cpp` and the Java scanners were not reviewed.
Environment: Linux, g++ 13, JDK 21. No Windows, MinGW, Wine, GPU, Minecraft or GitHub Actions run.

## Verified
| What | How | Result |
|---|---|---|
| Portable core, renderer logic, config UI logic (fake canvas) | `tests/`, ctest | 63/63 pass |
| Memory and undefined behaviour | `-DESP_SANITIZE=address,undefined` | 65/65 pass |
| Data races | `-DESP_SANITIZE=thread` | 64/64 pass |
| Agent | `run-java-tests.sh`, `agent_smoke.py` on JDK 21 | pass, against fake games |
| Release zip script | `test_package_release.py`; one run with the real jar and a stand-in exe | pass |
| Workflow files | parsed as YAML; the release job's two shell steps run on stand-ins | pass; **never run on GitHub** |
| `UdpListener.cpp` | syntax check against throwaway stubs plus Linux socket headers | no errors; says nothing about Windows API use |
| An old agent stays loaded after attaching a newer jar | reproduced with the fake game on JDK 21 | old version keeps sending: restart the game |
| Minecraft 26.1, Java 25.0.1, CLion build on Windows | **owner's report**, 2026-12-05, commit `3791cca` (build works, ESP works, boxes smooth) | not reproduced here; predates the commits below |

## Not verified
* Everything added after `3791cca` on real Windows: `main.cpp`, `EspOverlay.cpp`, `SelfTestApp.cpp`, `SetupApp.cpp`, `UdpListener.cpp`
  changes were not compiled with a Windows toolchain; `build-all.bat` and `agent\build.bat` were not run.
* The version check between a real exe and a real game; the HUD title.
* The release workflow, the location of the winpthreads license in MSYS2, the issue forms on GitHub.
* Whether the existing CI passes on GitHub (no run results were seen).
* Minecraft 1.21.11 and every other version; Fabric, Forge, NeoForge; every launcher.
* GPU device loss, multi-monitor and DPI behaviour, fullscreen handling, Windows timer effects on agent pacing
  (docs/windows-checklist.md). The owner's report did not mention these.
* Live skin services. The toolchain license summary in THIRD_PARTY_NOTICES.md.

## Known limitations
* Discovery of players, camera, items and entities is heuristic; entity categories need readable class names.
* Earlier simulation (previous phase, not re-run here): at about 1000 deg/s turns the smoother's average camera error was slightly
  worse than the old one (44 vs 40 px), while ordinary motion was much better.
* The version check compares only `VERSION`; different commits with the same number pass. It is not authentication.
* The session token does not protect against other programs of the same user (SECURITY.md). Recordings contain it, and names and positions.
* The release script's "exe is this version" check is a substring search.
* CI builds with current MSYS2 GCC, not CLion's GCC 15.2.
* `docs/compatibility.md` (older sections) and the README's "Tests performed" carry claims and test counts from earlier phases
  (Wine, cross-compile, JDK 17/25) that were not re-checked.
* No real-game structure fixture exists: both fixtures are synthetic.
* One license declaration choice to confirm: `GPL-3.0-only` (not "or later").

## Next steps, in order
1. Build this tree in CLion, run `mcesp --version`, `--selftest` and a normal session on 26.1.
2. Check that CI passes on GitHub; fix what the Windows job finds.
3. Add the `esp_structure.json` of 26.1 as the first real fixture.
4. Date the 0.1.0 changelog section, tag `v0.1.0`, and check the release zip on a PC without the toolchain.
5. Work through docs/windows-checklist.md; test 1.21.11.
