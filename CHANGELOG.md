# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versions follow [Semantic Versioning](https://semver.org/).

**Rule:** a change a user can notice (behaviour, option, file format, wire format, build or packaging) adds a line under `[Unreleased]`
in the same commit. Tests, refactors and typo fixes need none. To release: rename `[Unreleased]` to `[x.y.z] - date`, add a new empty
`[Unreleased]`, put `x.y.z` in `VERSION`, then tag `vx.y.z` (docs/releasing.md).

## [Unreleased]

### Added
- Ten real structure dumps (Forge 1.7.10, 1.8.9, 1.12.2, 1.16.5; Fabric 1.20.6, 1.21.11, 26.1.2, 26.2, 26.3, 26.4 rc 1) as test fixtures; compatibility table per version.
- FOV: the agent looks below every static game singleton for the method, and on versions without a camera object (1.7.10 - 1.12.2) sends the player's pose with the game's FOV.
- Entity categories on Forge 1.7.10 - 1.12.2 (`EntityZombie` names) and on clients with obfuscated names (read from the entity type's registry id and spawn group).

### Changed
- The Minecraft version shown by diagnostics is the game version, not the launcher's profile id (`1.8.9-forge1.8.9-11.15.1.2318-1.8.9` -> `1.8.9`); Forge without `--version` is read from Forge's constant.
- Releases accept tags with or without `v`, are checked on Windows, and are attached to a release made on the website.

## [0.1.0] - not yet tagged

First numbered version. The entries below were reconstructed from the git history of 2026-10-15 to 2026-12-05; no earlier releases exist.

### Added
- C++20 port of the external ESP: transparent Direct2D overlay, config window, friends with skin faces, profiles (2026-10-15 to 10-17).
- Java agent that finds players, items and the game camera by class structure and streams them over loopback UDP.
- GPU renderer (D3D11 flip swap chain, DirectComposition) with a GDI fallback and `--gdi`.
- Record and replay (`--record`, `--replay`, seek, bookmarks), golden jitter tests, wire tests and a fuzzer, CI with sanitizers.
- Wire v5 (session token, datagram numbers) and v6 (other entities, inspector rows).
- Self-test (`--selftest`), setup checklist (`--setup`), redacted diagnostics report and "Copy diagnostics", structure dumps and fixtures.
- Versioned settings in `%APPDATA%\external-esp`, profiles, tunable smoothing, rebindable hotkeys, themes, radar, tracers, entity categories,
  item filters, label declutter, graphs, entity inspector.
- The agent jar embedded in the exe; single-instance check.
- `VERSION` file, `--version`, and a version check between exe and agent (`--allow-version-mismatch` to skip it).
- GPL-3.0 license.

### Changed
- Player and item positions are smoothed using timestamped agent samples (default 120 Hz) and tick interpolation.
- The portable code was split into `src/core`, `src/platform` and a renderer interface.

### Fixed
- Dropped items were not found on Minecraft 26.1 (the stack is held in synched entity data).
- Camera and items disappeared when looking straight up or down.
- The player's render state could be mistaken for the camera.
- GPU device loss, DPI and display changes, agent reload after an overlay restart, config window scrolling.
