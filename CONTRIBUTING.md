# Contributing

## Scope first
Single-player or LAN testing with accounts you own (README, SECURITY.md). Changes that hide the tool from other software, evade
detection, or target servers the user does not control are not accepted.

## Build
README, "Build".

## Tests
```
sh tests/run-tests.sh                       # native tests (CMake + any C++20 compiler)
sh agent/test/run-java-tests.sh             # agent tests (JDK 8+)
python3 agent/test/agent_smoke.py           # the real jar in fake games
python3 scripts/test_package_release.py     # release script
```
Sanitizers: README, "Continuous integration". Golden jitter tests: docs/golden-tests.md. Things only a real Windows machine can show:
docs/windows-checklist.md. Fake games prove nothing about a Minecraft version.

## Code style
* C++20; `src/core` includes only standard and core headers (docs/architecture.md; the build enforces it).
* Match the surrounding code. `.clang-format` is close to it: format only the lines you touch (`git clang-format`). The tree is
  deliberately not mass-formatted.
* Java must compile with `--release 8`.
* Untrusted input is counted and dropped, never asserted on. Do not log per frame or per datagram.

## Commits
One addition per commit. Title: imperative, specific, sentence case, at most 72 characters, no trailing period, for example
`Smooth ESP boxes: timestamped 120 Hz agent samples, tick-accurate interpolation`. Body: why; what; **verification** (what was run and
the result, and what was not); compatibility (wire format, config format, exe/jar pairing, or "none"). Never write that something ran
on Windows or on a Minecraft version unless it did. Add a changelog line when a user can notice the change (CHANGELOG.md).

## Recording a replay for a bug report
1. Run `mcesp --record bug.esprec` and join your world.
2. Reproduce the problem, ideally within a minute (a few MB per minute). Note the time in the recording when it happens.
3. Stop with **hold End**.
4. Check it yourself: `mcesp --replay bug.esprec` (F6 pause, F7 step, `[` `]` seek, B bookmark).

**A recording is not redacted.** It holds player names, UUIDs, coordinates, item data and that session's token (docs/esprec.md). Only
share one from a world where you are happy to publish that, and send it privately if unsure. It shows what the agent sent, not the
game's screen: add a video or screenshot for visual problems.
