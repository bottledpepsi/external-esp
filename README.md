# external-esp (C++ port)

A transparent overlay that draws boxes, names, items and a minimap over **Minecraft Java**, and a Java agent that supplies the data.
The agent is loaded into the game's JVM, finds players, items and the game's camera by class structure, and streams them over loopback
UDP; the C++ overlay draws them with Direct2D.

## Scope
For **single-player or LAN testing with two accounts you own**, as reverse-engineering practice.

It is **not** a cheat for public servers: do not use it on servers you do not control. It does not hide from other software or evade
anti-cheat, and will not be changed to. It is not affiliated with Mojang or Microsoft (THIRD_PARTY_NOTICES.md).

## Quick start
1. Get `mcesp.exe`: from a release zip (check it against the `.sha256` file), or build it (below). You also need a JDK or a game
   runtime that can attach (docs/launchers.md).
2. Start Minecraft and join your world.
3. Run `mcesp`. The first start runs a checklist and says what is missing.
4. Move the mouse a little so the camera can be found. **Insert** opens the settings, **Delete** toggles the ESP, **hold End 3 s** exits.

No Minecraft at hand: `mcesp --demo`.

## Compatibility
| Minecraft | Java | Status | Evidence |
|---|---|---|---|
| 26.1 (vanilla) | 25.0.1 | **confirmed** | the project owner, 2026-12-05, commit `3791cca`: builds in CLion on Windows, ESP works in game, boxes smooth. Not re-run since the 0.1.0 release changes (version check, `--version`, HUD title) |
| 1.21.11 | not recorded | **untested** | not re-tested since the item fixes |
| any other version, Fabric / Forge / NeoForge | | **untested** | no evidence |
| synthetic fake games in `agent/test/fixtures` (not Minecraft) | 17, 21, 25 | **fixture only** | agent tests; they prove nothing about a real version |

"confirmed" needs a report from a real game. Details: docs/compatibility.md.

```
Minecraft JVM --(Attach API)-- esp-agent.jar --UDP 127.0.0.1:47615--> UdpListener thread
                                                                         | immutable snapshot, pointer swap
                     main thread: Smoother -> Camera -> EspRenderer + ConfigUi -> Gfx (Direct2D, GPU or GDI)
```

## Build (MinGW-w64, C++20)
Requirements: **JDK 8+** (builds the agent; also what runs the attach step) and **MinGW-w64 g++ 11+ with POSIX threads** (CLion's bundled one, MSYS2).

| Way | Command |
|---|---|
| One step | `build-all.bat` → `dist\mcesp.exe` (the agent jar is inside it; `dist\esp-agent.jar` is only a copy; `libwinpthread-1.dll` is added only if the toolchain cannot link it statically); finds CLion's/MSYS2's g++ itself |
| CLion / CMake | open the folder; first run `agent\build.bat`; build target `mcesp` (jar + DLL are copied next to the exe) |
| Manual | `agent\build.bat`, then `g++ -std=c++20 -O2 -Isrc -Isrc/core src/*.cpp src/core/*.cpp src/platform/*.cpp -DESP_VERSION=\"$(cat VERSION)\" -o mcesp.exe -ld2d1 -ldwrite -ldwmapi -lwinmm -lgdi32 -luser32 -lws2_32 -lwinhttp -lwindowscodecs -lole32 -luuid -lbcrypt -static-libgcc -static-libstdc++`, then put `esp-agent.jar` (and, if the link needed it, `libwinpthread-1.dll`) next to it. `build-all.bat` / CMake also embed the jar (docs/embedded-agent.md) |

Linker libs: `d2d1 dwrite` (Direct2D/DirectWrite) · `dwmapi` (DwmFlush = VSync) · `winmm` (1 ms timer) · `gdi32 user32` · `ws2_32` (UDP) ·
`winhttp` (skin downloads) · `windowscodecs ole32 uuid` (PNG decoding via WIC) · `bcrypt` (the per-session token). **Do not pass `-mwindows`** - the console subsystem is intentional (logs also go to `esp_log.txt`).
Do not use `-static`: it fails on CLion 2026's bundled GCC 15 (`undefined reference to __intrinsic_setjmpex`). Instead only libwinpthread is linked statically (`--whole-archive`), which makes the exe one file; CMake and `build-all.bat` test that at build time and fall back to copying `libwinpthread-1.dll` next to the exe if the toolchain cannot do it (the build log says which happened).

## Releases
Pushing a tag `vX.Y.Z` builds the release zip and attaches it to a GitHub release (docs/releasing.md).

## Continuous integration
`.github/workflows/ci.yml` runs on every push and pull request: the core tests on Linux, the agent on JDK 17/21/25 (build, Java tests, smoke test against the
fake games) and a Windows MinGW-w64 build with the native tests. The Windows job prints its `g++` version in the step summary (it uses MSYS2's current
UCRT64 GCC, which may differ from CLion's bundled GCC 15.2) and uploads `mcesp.exe` and `esp-agent.jar` as the `mcesp-windows-x64` artifact (plus `libwinpthread-1.dll` only if the exe still imports it, i.e. the static link fell back).

### Sanitizers
`cmake -S tests -B build/san -DESP_SANITIZE=address,undefined && cmake --build build/san -j && ctest --test-dir build/san --output-on-failure` runs the core tests under
ASan + UBSan (including `float-cast-overflow`, which `-fsanitize=undefined` does not enable); `-DESP_SANITIZE=thread` runs them under TSan. CI does both. `stress_test` runs every thread hand-off at once (UDP thread, render thread, HUD reader, recorder ring + writer, replay driver with a thread toggling pause/step/speed); each sanitizer build also contains a `selfcheck_*` test with a deliberate bug that the sanitizer must stop, so a silently inactive sanitizer fails the build.

## Run

First start: a one-time checklist tells you what is missing (Java, port, agent, ...); `mcesp --setup` runs it again, `mcesp --help` lists every option. See docs/setup.md, docs/cli.md, docs/ui.md, docs/hotkeys.md, docs/tuning.md, docs/config.md.
```
mcesp                      # normal: finds Minecraft, attaches the agent, draws the ESP
mcesp --version            # print the version (from the VERSION file)
mcesp --demo               # synthetic players, no Minecraft needed (try the UI / friends / profiles)
mcesp --list               # list java processes (two clients on one PC?)  then:  mcesp --pid 12345
mcesp --diagnostics r.txt    # write a REDACTED report (versions, settings, log tails) to attach to a bug report (docs/diagnostics.md)
mcesp --verbose              # also log DEBUG lines (esp_log.txt is capped at 1 MiB, one backup esp_log.1.txt)
mcesp --record s.esprec     # also save the raw agent datagrams + arrival times (docs/esprec.md) for replay / tests / bug reports
mcesp --replay s.esprec    # play a recording back (no Minecraft needed): F6 pause, F7 step, F8/F9 speed, [ ] seek, B bookmark, , . jump between bookmarks; --replay-speed X, --replay-loop
mcesp --screen             # overlay the whole monitor instead of tracking the game window
mcesp --no-inject          # don't auto-attach; prints the exact -javaagent line (with this session's token) to start the game with; --token T fixes the token, --no-auth turns the check off
mcesp --java "C:\...\jdk-21\bin\java.exe" --open-config --port 47616 --jar C:\path\esp-agent.jar
```
Hotkeys (rebindable): **Insert** config · **Delete** toggle ESP · **hold End 3 s** exit. They act only while the game or overlay has focus.
Opening the config removes click-through and takes keyboard focus; closing it (or clicking back into the game) restores both.

## The three data sources
**Items (agent).** Item entities are found without any Minecraft name. An *ItemStack* is a small class with an `int` (the count; `0` = empty stack) and a resolvable item id: a public no-arg `String` method returning a translation key
(`item.minecraft.diamond_sword`, legacy `item.diamondSword`), or - if the stack has no such method - the id from its item reference (an Item object with that method, or a registry holder printing `ResourceKey[minecraft:item / minecraft:diamond_sword]`).
An *item entity* is a positioned entity from which a non-empty stack is **reachable through a short path of small objects**: in real Minecraft the `ItemEntity` has no stack field, the stack sits in `entityData -> DataItem[] -> value`
(next to `initialValue`, which holds the empty stack), so the path is found by a bounded graph search per entity class and replayed per entity. A ~0.25-block hitbox filters item frames/arrows.
They are read from the level's entity storage (found by generic element type / runtime elements). Per item the agent sends position, hitbox, count, id, enchantments and the tag text:
up to 1.20.4 the stack's NBT prints itself as SNBT (`{Enchantments:[{id:"minecraft:sharpness",lvl:5s}]}`) and enchantments are parsed from it; from 1.20.5 the component graph is searched for
`Map<Holder,Integer>` enchantment maps. The nearest 48 items are sent; labels show `Name xN`, the enchantments (curses red) and optionally the raw tags (ITEMS tab).

**Camera (agent).** The camera object is identified **by value**: its position stays near the local player's eye and two of its float fields track the player's yaw and pitch (this needs the player to
turn their head a little; until then the HUD says `cam: reconstructed`). The FOV comes from the game itself: the renderer's method taking `(Camera, float, boolean)` or `(float, boolean)` and returning degrees -
the one the game uses to build its projection - so sprint/speed/bow/underwater effects are included. Camera distance from the eye gives **first / third person (behind / in front)**.
The C++ side uses that exact pose and FOV; if the camera or FOV method cannot be found it falls back to the player's eye + the configured FOV. Entity **hitbox sizes** (sneaking = shorter) come from the AABB field.

**Skins (C++).** Friends get their real skin face (same pipeline as the C# tool): UUID from the agent if it is an online-mode (v4) UUID, else Mojang API by name → disk cache → Crafatar 16x16 avatar → fallback:
session server textures → skin PNG → head + hat layer composited. WinHTTP downloads, WIC decodes, results are cached in `%TEMP%\mc_esp_avatars`; failures retry after 60 s; a letter placeholder shows meanwhile.
Base URLs can be overridden with `ESP_MOJANG_API`, `ESP_CRAFATAR`, `ESP_SESSION_API` (mirrors / tests).

## Wire format v3 (`Wire.h`, `agent/.../Snapshot.java`)
`MCRADAR 3 / S status / C x y z yaw pitch fov mode / L|P name x y z yaw pitch health w h uuid / I x y z w h count key ench tags` (free text percent-encoded, `-` = unknown). v1 and v2 packets still parse.

## Config & persistence
`esp_config.json`, `friends.json`, `profiles/<name>.json` in `%APPDATA%\external-esp` (older builds kept them next to the exe; they are copied over once, see docs/config.md); files from the C# tool load unchanged. Added keys: `Fov` (fallback), `VSync`, `Smoothing`, `ShowHealth`, `ShowItemEnchants`, `ShowItemTags`, `LabelDeclutter`, `LabelFadePct`.
Tabs: GENERAL · PLAYERS (+friends) · TRACERS · ITEMS · MINIMAP · PROFILES · HOTKEYS. Left-click cycles a preset, right-click goes back, the title bar drags, the wheel scrolls.

## Tests performed (and what was NOT)
* Native tests (`tests/run-tests.sh`, needs cmake; builds `tests/CMakeLists.txt` and runs ctest; CI runs them on Linux, under ASan+UBSan and TSan, and built with MinGW on Windows):
  config/JSON (incl. C# files), friends, profiles, item text, projection at 4 yaws/pitch/FOV edge, smoother (players + camera); the wire parser (Java-encoder corpus, 216 hostile
  datagrams, a seeded fuzzer, every validation rule, version handshake, token, datagram numbers); the `.esprec` format, recorder (lock-free ring), replay (fake clock); golden
  pixel-jitter tests on a synthetic recording; logger (rotation, injection), diagnostics (redaction), clipboard; and a concurrency stress test of every thread hand-off.
* Java side (`agent/test/run-java-tests.sh`, JDK 17/21/25): the wire encoder, option parsing and version negotiation, the logger. `agent/test/agent_smoke.py` loads the real jar into the fake games and checks
  what comes out on UDP.
* Agent vs a fake game with Minecraft-like structure (obfuscated names; Vec3 and plain-double layouts; decoys): players/local/yaw/pitch/health/hitbox/uuid; **camera + private `getFov` method found by reflection with FOV sweeping 63-77**; first- and third-person (distance 4.00, mode 2);
  items in NBT style (both `id`/`lvl` orders) and component style, item frame filtered; JDK 17, 21 and 25.
* Full chain under **Wine + Xvfb**: agent → UDP → overlay with `cam: exact`, items with enchantment lines and tag text; config UI driven with synthetic input; skins against a local mock of Mojang/Crafatar/session servers
  (Crafatar path and the session-texture fallback incl. hat compositing).
* Phase 2 (compatibility/robustness), see docs/compatibility.md for what each piece was and was not verified with: structure dumps and **fixtures** (a fake game rebuilt from `esp_structure.json`, 2 synthetic ones ship, 0 real);
  discovery **fallback chains** with fixture variants; the agent's reload on a second load; the self-test; the process-selection, inject-retry, device-recovery, window-state and adapter-choice logic as portable tested headers;
  the whole exe **cross-compiled against real Windows headers** (mingw-w64 11 on Linux) and its non-graphical paths run under Wine.
* **Not tested by the authors of the code** (the owner's report in the compatibility table is separate): a real Minecraft install, real-Windows behavior (click-through/focus, `DwmFlush` pacing, Attach on Windows), the live Mojang/Crafatar services, and discovery against real Minecraft classes. Treat the first run as a test; read `esp_log.txt`, `esp_agent.log`, `esp_layout.json`.

## Known limits
* **Camera/FOV discovery is heuristic.** It needs a few seconds of head movement; if the renderer's FOV method has a different signature in your version, the pose is still exact but FOV falls back to the config value (HUD/GENERAL tab say which). Zoom/FOV mods may differ.
  Calibrate in first person; in front-view third person the angle match accounts for the 180° flip.
* **Enchantment/tag extraction** relies on `toString()` of NBT tags (<=1.20.4) and of component holders (>=1.20.5); legacy numeric enchantment ids show as `Enchant #16`. Items that are not dropped items but carry a stack (fireworks, thrown potions) can appear as items.
* **Skins:** need internet; offline/cracked players have v3 UUIDs, so they are looked up by *name* (like the original) - a premium account with the same name shows that account's skin, unknown names keep the letter placeholder.
* Health shows only where the method is literally `getHealth`. Exclusive fullscreen can't be overlaid (it is detected heuristically and logged). Two clients on one PC: pass `--pid` or `--title` (more than one is refused, not guessed).
* Newer JDKs restrict `sun.misc.Unsafe` (add `--sun-misc-unsafe-memory-access=allow`) and warn about dynamic agent loading (`-XX:+EnableDynamicAgentLoading`, or `--no-inject` + `-javaagent`).

## Troubleshooting
| HUD / log says | Fix |
|---|---|
| `waiting for minecraft` | game not running / window not titled "Minecraft": try `--list`, `--pid`, `--screen` |
| `attach failed ... no Attach API` | install a JDK 17+ and pass `--java` |
| `cam: reconstructed` | normal until you turn your head; if it never changes see `esp_layout.json` → `camera` |
| `camera: reconstructing (look up or down once to calibrate)` | the agent has found a candidate camera but will not trust its pitch until you have looked up or down by a degree. Until then the overlay builds the camera from the player's own angles (accurate in first person). Boxes that sit a few degrees off *after* `Camera found` mean a wrong camera was chosen: the log line `Camera found. camera: ... yaw=... pitch=...` should name `Camera.yRot` / `Camera.xRot` (or the equivalent); send `esp_agent.log` if it names something else (`bodyRot`, `capeLean`, ...) |
| `SkinCache: GET ... WinHTTP error 12029/12007` | no network / blocked; set `ESP_*` mirrors or accept placeholders |
| `Cannot listen on 127.0.0.1:47615` | another instance is running; use `--port` |
| `agent jar not found` | run `agent\build.bat` **before** building the exe (it is embedded at build time), or pass `--jar` |
| `agent ok: ... 0 item(s) [items A/B ent]` | `B` = entities the agent can see, `A` = how many were recognised as item entities. `B = 0`: entity container not found (see `esp_agent.log`, "Entity container"). `B > 0, A = 0`: open `esp_items_debug.txt` (written ~5-35 s after the problem starts, next to `esp_layout.json`) - it lists each entity class, what is reachable from it and where the search stopped. Send that file + `esp_agent.log`. |

## Exe and jar versions
The overlay refuses an agent of another release (docs/wire.md). After upgrading, restart Minecraft: a running game keeps the old agent.

## License
Copyright (C) 2026 bottledpepsi. Licensed under the GNU General Public License, version 3 only (SPDX `GPL-3.0-only`), see `LICENSE`.
There is no warranty. Third-party notices and a note on Minecraft: `THIRD_PARTY_NOTICES.md`.

## Layout
`src/core/` portable C++ library, `src/platform/` its operating-system calls, `src/` app logic and the Windows overlay (docs/architecture.md) ·
`agent/src/mcradar/` Java (Agent, Attach, Probe, AuxSearch, CameraScanner, ItemScanner, Tags, Mem/Acc/FieldPath, Snapshot) + `build.bat|sh` + `test/` fake game · `tests/` host unit tests.
