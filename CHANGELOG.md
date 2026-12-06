# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versions follow [Semantic Versioning](https://semver.org/).

**Rule:** a change a user can notice (behaviour, option, file format, wire format, build or packaging) adds a line under `[Unreleased]`
in the same commit. Tests, refactors and typo fixes need none. To release: rename `[Unreleased]` to `[x.y.z] - date`, add a new empty
`[Unreleased]`, put `x.y.z` in `VERSION`, then tag `vx.y.z` (docs/releasing.md).

## [Unreleased]

### Changed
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
