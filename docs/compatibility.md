# Compatibility: what is claimed, what was verified, and how

Written at the end of "Phase 2"; the Minecraft table was updated on 2026-12-05. The "not verified" entries below describe what the code's authors could check; where the owner's report covers one (building with the CLion toolchain, running on real Windows), the table above wins. The rule used throughout: a thing is called verified only for the exact way it was checked; "synthetic" is never "works on version X".
Environment of the verification below: Linux sandbox, JDK 17 / 21 / 25 (OpenJDK), g++ 13, mingw-w64 11 cross-compiler (GCC 13, real Windows headers), Wine 9.0 + Xvfb + Mesa software GL.
**No Windows machine, no real GPU, no real Minecraft, no launcher was available.**

## Minecraft versions
| version | status | evidence |
|---|---|---|
| 26.1 (vanilla), Java 25.0.1 | confirmed by the project owner, 2026-12-05, commit `3791cca`: builds in CLion on Windows, ESP works in game, boxes smooth | not reproducible in the test environment; **no dump from it exists in the repo**; the 0.1.0 release changes were not re-run |
| 1.21.11 | untested since the item fixes | |
| every other version, Fabric/Forge/NeoForge | **unknown** | 0 real fixtures. Two synthetic fixtures (dumps of this repo's own fake games) prove the dump -> rebuilt game -> discovery round trip, nothing about a version |

How to change that: `mcesp --selftest` on a version, send `esp_selftest.txt` + `esp_structure.json`; drop the structure in `agent/test/fixtures/<version>/` with `real: true` (docs/fixtures.md).

## Java (the game's JVM and the build)
| | status | evidence |
|---|---|---|
| agent bytecode | Java 8 (`--release 8`) | built that way; run on 17/21/25 |
| Java unit + fixture + chain + regression + pacing tests | pass on JDK 17, 21, 25 | this environment (CI matrix 17/21/25 runs them) |
| real-jar smoke tests (10 cases incl. a second Attach, self-test, dump) | pass on JDK 21 and 25 | `agent_smoke.py`, real `VirtualMachine.attach` into fake games on Linux |
| JDK 8 | not run | the reload / self-test smoke cases skip below JDK 9 |

## Discovery (agent)
Chains with a named winner, per-class caching, negative caching reset on a world change, time budgets; all exercised through fixture variants (what each mechanism does is in
`CHANGELOG.md`; each was disabled in turn and its test failed). They are **insurance against structures nobody has seen**; whether a real version needs stage 2/3, the getter,
the relaxed camera match or an ancestor FOV method is unknown.

## Overlay / Windows
| area | verified | not verified |
|---|---|---|
| compiles | whole exe against real Windows headers (mingw-w64 11, GCC 13), clean under `-Wall -Wextra`; CI builds it with current MSYS2 GCC | the user's GCC 15.2 toolchain |
| process selection, inject retry policy, GPU recovery decisions, window classification, adapter choice, self-test report/exit codes, interval statistics | portable headers with unit tests (25 native tests) | their use against real processes, GPUs, windows |
| start-up, flags, logs, legacy renderer, UDP path, agent restart handling, session reset | under Wine + Xvfb with a Linux fake game as the data source | real Windows |
| GPU renderer (D3D11 + DirectComposition), device loss at run time, runtime switch to GDI | compile only (Wine has no DirectComposition: it falls back to the legacy renderer) | everything at run time: `docs/windows-checklist.md` items 1, 4 |
| per-monitor DPI, multi-monitor | compile + logging + fallback chain under Wine | real scaling, a second monitor |
| fullscreen / z-order | a probe with stand-in windows under Wine (9 checks) | real exclusive fullscreen, GLFW fullscreen, Windows 10/11 z-order, DWM cloaking |
| timer resolution / pacing | tools and statistics; JDK sources read (docs/pacing.md) | **any** Windows timing number |
| launchers (vanilla, Prism, MultiMC, ATLauncher, Lunar, ...) | the selection rules on hand-made process lists | any real launcher |
| attach on Windows | the Attach code on Linux; failure hints match this code's own messages | a real Windows attach, the hint texts against real failures |

## Behaviour changes worth knowing
* Client selection is explicit: several clients, or no window titled "Minecraft" with other Java windows around, are **refused** (with a list), not guessed. `--pid`, `--title`, `--exe` choose.
* A failed attach is retried with growing delays instead of every 30 s.
* The overlay drops all state when the game or agent restarts.
* GPU device loss now ends in the GDI renderer instead of retrying forever.

## Mobs, projectiles and experience orbs (wire v6)

With wire 6 (the default when the overlay is v6 or newer) the agent also reports every entity that is neither a player nor a dropped item, in the same 10 Hz walk over the entity list that finds the items. What each one *is* is decided from the **class names** (`EntityKinds.java`): the simple name of the entity's class and of its superclasses.

* *Hostile* (`Zombie`, `Skeleton`, `Creeper`, ... or anything under `Monster` / `HostileEntity`), *Neutral* (`Enderman`, `Wolf`, `IronGolem`, `Bee`, ...), *Passive* (`Cow`, `Villager`, `Axolotl`, ... or anything under `Animal`), *Projectile* (arrows, tridents, snowballs, fireballs, ... or anything under `Projectile`), *Experience orb*.
* A living thing (a `Mob` / `LivingEntity`) that matches none of that is *Other*.
* Players, items, item frames, armor stands, boats, minecarts, markers and similar are never reported here.

**This needs readable class names.** Clients whose class names are the obfuscated one- and two-letter ones (`a`, `bgb`) match nothing: the agent then reports no entities at all, never a wrong category - the status text reads `mobs 0` and the overlay simply has none to draw. Mojang-mapped and Yarn-mapped (and unobfuscated) clients work. The class table is a fixed list; a mod's new mob is placed by its base class when it has one the tables know (a hostile under `Monster`, a passive under `Animal`), else it is *Other*.

The agent learns each entity class once (the same bounded search budget as the item classes, logged as `Entity class: ... -> kind N`), reads the position and hitbox through the same structure the players use, and the health through the same getter. Up to 128 entities are sent, nearest first; the agent does not look for them at all when the overlay only reads wire 5 or older.

The inspector (docs/ui.md) is the quickest way to see *why* an entity has the category, position or health it has: it shows the class chain the category was decided from and the field path each value is read from. The agent option `ctl=<absolute path>` names its request file; the overlay passes it on attach, and a path containing `;` or `=` (the option separators) is not passed, which leaves the inspector off.

