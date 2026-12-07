# Compatibility: what is claimed, what was verified, and how

Written at the end of "Phase 2"; the Minecraft table was updated on 2026-12-05. The "not verified" entries below describe what the code's authors could check; where the owner's report covers one (building with the CLion toolchain, running on real Windows), the table above wins. The rule used throughout: a thing is called verified only for the exact way it was checked; "synthetic" is never "works on version X".
Environment of the verification below: Linux sandbox, JDK 17 / 21 / 25 (OpenJDK), g++ 13, mingw-w64 11 cross-compiler (GCC 13, real Windows headers), Wine 9.0 + Xvfb + Mesa software GL.
**No Windows machine, no real GPU, no real Minecraft, no launcher was available.**

## Minecraft versions
Status words: **confirmed** = a person ran the overlay on that version and reported that it works (only that counts as "works"); **dump-verified** = a real
`esp_structure.json` from that version is a fixture here and the agent's discovery reproduces everything the dump says it found, nothing more (the overlay was not
reported on); **untested** = no real data. The dumps were taken by the project owner on 2026-12-06 (Windows, Java 8 for 1.7.10 - 1.16.5, Java 21 for 1.20.6 and
1.21.11, Java 25 for 26.x). `mcesp --selftest` output was not collected for them.

| version (loader) | status | players, local player | items | camera | FOV | entity categories (mobs, projectiles) |
|---|---|---|---|---|---|---|
| 1.7.10 (Forge) | dump-verified | found | found (`EntityItem`) | no camera object exists: the player's pose is sent, **first person only** | not found in the dump; the new search (below) is untested on the real game | readable `EntityX` names, handled now: untested on the real game |
| 1.8.9 (Forge) | dump-verified | found | found | as 1.7.10 | as 1.7.10 | as 1.7.10 |
| 1.12.2 (Forge) | dump-verified | found | found | as 1.7.10 | as 1.7.10 | as 1.7.10; the version string is unknown to the dump (see below) |
| 1.16.5 (Forge) | dump-verified | found | found | found | **missing in the dump**: it hangs under another singleton, the new search should find it (untested) | readable `XEntity` names |
| 1.20.6 (Fabric) | dump-verified | found | found | found | found (`GameRenderer`, `double`) | names are `class_NNNN`: **read from the entity type id** now, untested on the real game |
| 1.21.11 (Fabric) | dump-verified | found | found | found | found | as 1.20.6 |
| 26.1.x (Fabric) | **confirmed** for 26.1 (owner, 2026-12-05, commit `3791cca`); the 26.1.2 dump is verified | found | found | found | **missing in the dump**: the method's shape in 26.x is not known to this code | readable names |
| 26.2 (Fabric) | dump-verified | found | found | found | missing, as 26.1.2 | readable names |
| 26.3 (Fabric) | dump-verified | found | found | found | missing, as 26.1.2 | readable names |
| 26.4 release candidate 1 (Fabric) | dump-verified (a release candidate, not a release) | found | found | found | missing, as 26.1.2 | readable names |

What the dumps showed, and what changed because of it:
* **Items** are found in every version through the entity's synched-data map (1.7.10 - 1.16.5: `DataWatcher` / `EntityDataManager`; 26.x: `SynchedEntityData`) and
  through equipment arrays. Some dumps also list a mob that holds an item, a renderer or a render state next to the real item entity: harmless (the item list is
  filtered by hitbox size) and kept out of the fixtures (`unreproducible:` in `fixture.txt`).
* **Camera**: 1.7.10, 1.8.9 and 1.12.2 have no camera object (the game builds the view from the entity), so none can be found. The overlay then reconstructs the view
  from the player, as before; new: when the game's FOV method is found the agent also sends the game's own FOV with the player's pose. Third person on these
  versions is not supported (the game does not store where its third-person camera is).
* **FOV**: the old search looked only on the camera's path and the objects next to it. Added: a bounded search below every self-typed static singleton (the game
  object, not only the object that holds the camera). It is tested against stand-ins of both shapes (`FovRootTest`); whether it finds `GameRenderer.getFOVModifier` in a
  real 1.7.10 - 1.16.5 is **not yet verified**. 26.x stays unsolved until the method's signature is known.
* **Entity categories** needed readable class names. Forge 1.7.10 - 1.12.2 names are `EntityZombie`: now understood. Fabric's `class_1642` is not readable: now
  the agent reads the entity's `EntityType`, which prints its registry key (`entity.minecraft.zombie`), and its spawn group. Tests use stand-in classes; the real
  `EntityType` was not available to check (the dumps do not contain it), so this is **unverified on the real game**.
* **Version strings** from launchers are profile ids (`1.8.9-forge1.8.9-11.15.1.2318-1.8.9`); they are now reduced to the Minecraft version. A Forge 1.12.2 launch that
  passes no `--version` and ships no `version.json` is read from Forge's own version constant (untested on the real game; the 1.12.2 dump says `unknown`).

How to change a status: `mcesp --selftest` on a version, send `esp_selftest.txt` + `esp_structure.json`; drop the structure in `agent/test/fixtures/<version>/` with `real: true` (docs/fixtures.md).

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

