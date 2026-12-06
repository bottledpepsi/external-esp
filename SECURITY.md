# Security

## Scope
For single-player worlds, or LAN worlds between accounts you own, as reverse-engineering practice. Do not use it on servers you do not
control. The project does not try to hide from, or get around, anything that detects or blocks agents or overlays, and changes that
would do so are not accepted.

## What runs where
* The **agent** is Java code loaded into the game's JVM (Attach API or `-javaagent`). It runs with the game's rights. Only load a jar you
  built, or one from a release whose checksum you verified.
* The **overlay** receives UDP on **127.0.0.1 only** (default port 47615, `src/UdpListener.cpp`). Nothing listens on the network.

## Session token
Each start the overlay creates 128 random bits, passes them to the agent, and drops datagrams without them (docs/wire-format.md).
It stops other programs and stale agents from feeding the overlay by accident. It does **not** protect against a program running as
your user: the token is visible on the attach helper's command line and in the game's JVM options, and such a program could load its own
agent anyway. `--no-auth` turns the check off. The release-version check is a compatibility check, not a security control.

## Files the agent and overlay read or write
* The agent reads a small request file (`agent.ctl` in the settings folder) for the entity inspector.
* The embedded jar is extracted under `%LOCALAPPDATA%\external-esp\agent` and re-written if its hash differs (docs/embedded-agent.md).
* Logs, structure dumps and recordings are written locally. Recordings hold player names, UUIDs, coordinates and the session token.
  `--diagnostics` redacts; it is a filter, not a guarantee (docs/diagnostics.md).

## Network use
For friends' skin faces only, the overlay sends their name or UUID to Mojang's API / session server and to Crafatar over HTTPS
(`src/SkinCache.cpp`). With no friends added, no face is requested. `ESP_MOJANG_API`, `ESP_CRAFATAR` and `ESP_SESSION_API` replace those
addresses; an `http://` value is used without encryption.

## Untrusted input
Datagrams are treated as hostile (limits in docs/wire-format.md; fuzz test `tests/wire_fuzz_test.cpp`).

## Reporting a problem
Use GitHub's private vulnerability reporting if the repository offers it; otherwise open an issue that says a security problem exists,
without the details, and wait for a reply. There is no response-time promise.
