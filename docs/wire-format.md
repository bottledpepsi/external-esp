# Wire format (agent -> overlay), versions 1 to 6

The agent sends one UDP datagram (to `127.0.0.1:47615`) about 120 times a second. It is plain UTF-8 text, one record per line. The producer
is `agent/src/mcradar/Snapshot.java` (`encode`), the consumer is `src/core/Wire.cpp` (`ParseDatagram`). `tests/data/wire/*.dgram` are real encoder
outputs that the C++ tests parse (see `agent/test/README.md`).

```
MCRADAR 6                                                            header: protocol version (1-6 accepted)
K <token>                                                            v5: the session token (see below), second line
V <version>                                                          release version of the agent (see below), v4+
Q <session> <seq>                                                    v5: agent run id (8 hex) and datagram number, for loss accounting
T <nanoTime>                                                         v4: instant the agent read the game state (agent clock, ns)
S <status text>                                                      status line shown in the HUD
C <x> <y> <z> <yaw> <pitch> <fov|-> <mode>                           v3+: the game camera; mode 1 first / 2 third-back / 3 third-front
L <name> <x> <y> <z> <yaw|-> <pitch|-> <health|-> <w|-> <h|-> <uuid|->    the local player
P <name> <same columns as L>                                         every other player
F 1                                                                  v4: an item list follows (absent = keep the previous list)
I <x> <y> <z> <w|-> <h|-> <count> <key> <ench|-> <tags|->            v3+: a dropped item; key/ench/tags are percent-encoded
E <id> <kind> <x> <y> <z> <w|-> <h|-> <health|-> <label|->           v6: any other entity worth drawing (see below); sent with the items
```

`-` means "unknown". Columns are separated by spaces or tabs, lines by `\n` (a trailing `\r` is ignored), unknown tags and lines shorter
than two characters are skipped. Versions 1 (yaw only), 2 (+ pitch, health), 3 and 4 (+ `T`, `F`) are still parsed; v5 adds the `K` line, v6 the `E` lines.

## Versions

| v | Adds | Notes |
|---|---|---|
| 1 | `S`, `L`, `P` (name, position, yaw) | parsed; no agent in this tree writes it |
| 2 | pitch and health on `L` / `P` | parsed only |
| 3 | `C` camera, `I` dropped items; width, height, uuid on `L` / `P` | parsed only |
| 4 | `T` sample stamp, `F` list marker | the oldest the current agent writes |
| 5 | `K` session token, `Q` session and number | required by the default overlay |
| 6 | `E` other entities, `X` inspector rows | newest |

The `V` release-version line is not tied to a protocol number (v4 and later).

Compatibility rules:
* A parser accepts v1-v6 and rejects any other number. Unknown line tags are skipped, so a line may be added without a new number if
  ignoring it is harmless.
* A tag is honoured only from the version that introduced it.
* A datagram without `F` from v4 on keeps the previous item and entity lists.
* Parsing is more lenient than the running overlay: by default it also requires the token (v5+) and the matching `V` line, so in
  practice it runs with its own agent only. `--no-auth` and `--allow-version-mismatch` relax that.

## Examples

Each block below is parsed by `tests/wire_doc_test.cpp`, with no line ignored.

```wire v1
MCRADAR 1
S ok
L Alice 100.0 64.0 -50.0 12.5
P Bob 90.5 70.0 -60.25 12.5
```

```wire v2
MCRADAR 2
S ok
L Alice 100.0 64.0 -50.0 12.5 -3.25 17.5
P Bob 90.5 70.0 -60.25 - - -
```

```wire v3
MCRADAR 3
S ok
C 97.93 65.62 -45.45 -175.83 18.91 68.02 2
L Alice 100.0 64.0 -50.0 12.5 -3.25 17.5 0.6 1.8 069a79f4-44e9-4726-a5be-fca90e38aaf5
I 98.0 64.0 -52.0 - - 37 minecraft:cobblestone - -
```

```wire v4
MCRADAR 4
V 0.1.0
T 123456789012345
S ok
L Alice 100.0 64.0 -50.0 12.5 -3.25 17.5 0.6 1.8 -
F 1
I 98.0 64.0 -52.0 0.25 0.25 1 minecraft:diamond_sword minecraft:sharpness@5 -
```

```wire v5
MCRADAR 5
K 0123456789abcdef0123456789abcdef
Q abcdef01 7
V 0.1.0
T 123456789012345
S ok
P Bob 90.5 70.0 -60.25 12.5 -3.25 17.5 0.6 1.8 -
```

```wire v6
MCRADAR 6
K 0123456789abcdef0123456789abcdef
Q abcdef01 8
V 0.1.0
T 123456789022345
S ok
F 1
E 1234567 1 92.5 64.0 -47.25 0.6 1.95 20.0 Zombie
X 1234567 class Zombie
```

Real encoder output: `tests/data/wire/*.dgram`.

## Version handshake

Both programs are built from the same source and should be rebuilt together, but a mismatch (old jar next to a new exe, or the other way round)
must not fail silently:

* **Overlay -> agent**: the overlay starts the agent with `wire=N` in its option string, N = the newest protocol it can read (`wire::kMaxVersion`).
  The agent writes `min(N, Snapshot.WIRE_VERSION)`. An overlay that passes no `wire=` (an older build, or a hand-written `-javaagent` line) counts as v4, so a
  newer agent stays readable by an older overlay. The agent logs the negotiation to `esp_agent.log`
  (`Wire protocol: overlay reads up to v4, agent writes up to v4 -> sending v4`), with a warning when the sides disagree.
* **Agent -> overlay**: the header says which version follows. `ParseDatagramEx` reports `Ok`, `NotOurs` (not `MCRADAR <n>`: some other program, or garbage) or
  `UnsupportedVersion` (n outside 1..`kMaxVersion`). When an agent of an unreadable version is heard and nothing readable has come in for 3 s, the HUD status line
  says *"agent speaks wire protocol v7, this overlay reads v1-v6: rebuild mcesp.exe and esp-agent.jar together"* (and the log warns once per version). A readable but
  old agent (v1-v3: no `T` stamps) is flagged too: *"agent speaks the old wire protocol v3 (this overlay: v6): rebuild esp-agent.jar ..."*.
* `mcesp --no-inject` prints the full line with these options: `-javaagent:esp-agent.jar=port=47615;hz=120;wire=6;token=...`.

## Release version (`V`)

The exe and the jar must come from the same release (the `VERSION` file). The agent writes `V <version>` in every datagram; the overlay drops
datagrams whose version differs or is missing, and the HUD says which versions it saw. `--allow-version-mismatch` turns the check off. It
compares the release number only: two builds of different commits with the same `VERSION` pass. Older parsers skip the line, so the wire
protocol number did not change. A jar embedded in the exe always matches **unless an older agent is still loaded in the running game**:
attaching again reuses the classes already loaded, so restart Minecraft after upgrading.

## Session token (v5)

Anything on the machine can send a UDP datagram to `127.0.0.1:47615`. To keep other programs (and an agent left over from an earlier overlay session) from feeding
the overlay fake players, the overlay generates **128 random bits at start-up** (`BCryptGenRandom`; if the OS generator fails it refuses to start), hands them to
the agent it attaches (`token=<32 hex>` in the agent options, together with `wire=5`) and **drops every datagram that does not carry them**: a `K <token>` line,
compared in constant time. Dropped datagrams are counted (`StreamIngest::AuthFailures`), one warning per (reason, version) is logged however the failures interleave, and
the HUD says *"agent sends no session token (wire v4): rebuild esp-agent.jar together with mcesp.exe, or run mcesp --no-auth"* or *"datagrams with a wrong session token
are being ignored"*. Replay is exempt (a recording was authenticated when it was made; the token is stored in it, see `docs/esprec.md`).

* `mcesp --token T` uses a fixed token (16-64 letters/digits) and `mcesp --no-auth` turns the check off (logged as a warning). With `--no-inject` the exact
  `-javaagent:esp-agent.jar=port=...;wire=5;token=...` line is printed at start-up.
* A v4 agent has no token, so a token-checking overlay refuses it - rebuild the jar (an older exe still works with this jar: without `wire=` the agent speaks v4).

**What it does not protect against.** The token is visible in the command line of the short-lived attach helper process and in the target JVM's agent options,
so any process running as the same user can read it. It stops accidents and other programs, not malware that already runs as you; nothing can, because that
malware could equally attach its own agent to the game.

## Datagram numbers (v5)

Without numbers, a lost, duplicated or reordered datagram is invisible: the overlay only sees "newer data". The agent therefore writes `Q <session> <seq>`
(right after `K`): `session` is a random 32-bit id of this agent run (8 hex digits), `seq` counts every datagram it sent in that run (1, 2, 3, ...; wraps at 2^32; counted even
if the send failed, so a gap means a datagram that never arrived). `StreamIngest::NoteSequence` looks at **every** datagram the socket delivers - also those the live
loop will not publish because a newer one is already waiting - and counts:

| Counter | Meaning | What happens to the datagram |
|---|---|---|
| lost | numbers that never arrived (a late arrival takes its loss back) | - |
| reordered | arrived after a newer one | dropped (publishing it would move the world back in time) |
| duplicates | the same number again | dropped |
| sessions | a different session id = the agent restarted | accepted; numbering starts over (so a restart is never mistaken for reordering) |

The HUD status line shows `UDP: 18 lost, 0 reordered, 5 duplicate of 305` once something is wrong, and the log repeats it at most every 10 s (and at the end of the
session). Loopback UDP almost never loses anything unless the receiver is too slow; a steady loss count points at an overloaded overlay thread. Datagrams without a `Q`
line (v1-v4) are not numbered and always accepted. Replay does not check numbers (a looping recording restarts them).

## The parser treats the datagram as untrusted input

Any process on the machine can send a datagram to the port, and a bug in the agent can send nonsense, so `ParseDatagram` validates everything
(constants in `src/core/Wire.h`, namespace `wire`):

| What | Rule |
|---|---|
| Number (`Q`) | only in v5: `<1-8 hex digits> <0..4294967295>`, otherwise the line is dropped |
| Token (`K`) | only in v5; 1-64 letters/digits, otherwise the line is dropped (and the datagram has no token) |
| Header | exactly `MCRADAR <1-3 digits>` then end of line or a space. `MCRADAR 4junk` is not ours (and `MCRADAR 10` is no longer read as v1: it is an unsupported version). A version outside 1..6 is rejected as `UnsupportedVersion` |
| Numbers | plain decimals only (`-`, digits, `.`, `e`/`E`): no `nan`, `inf`, hex floats, `+`, no 1e999. Must be finite |
| Coordinates | `abs(v) <= 1e8` (the world border is 3e7). A line with a bad coordinate is dropped |
| Angles | `abs(v) <= 1e6` degrees; otherwise the angle is "unknown" |
| Health | `0 .. 1e5`; otherwise unknown |
| Box width/height | `> 0 and <= 64`; otherwise the size is unknown |
| FOV | `1 .. 179`; otherwise unknown (the configured FOV is used) |
| Camera mode | integer 1-3; anything else is 1 |
| Item count | clamped to `1 .. 1 000 000` before it is converted to `int` (a `nan` or `1e30` there was undefined behaviour) |
| `T` stamp | a whole signed 64-bit integer; otherwise ignored. Any value is accepted; the arithmetic on it wraps (`tests/invariants_test.cpp`) |
| Per datagram | at most 256 `P` lines, 1024 `I` lines and 512 `E` lines are kept (the rest are counted in `ignoredLines`), 32 enchantments per item |
| Text | names 64 bytes, uuid 40, status 256, item key 128, enchant text 1024, tags 4096. Text is forced to valid UTF-8 (each bad byte becomes U+FFFD, so overlong forms, surrogates and values above U+10FFFF cannot get through) and control characters become `?`. Percent escapes are decoded first, so `%00` or `%FF` cannot smuggle a NUL or invalid byte in. Truncation never splits a character |

`WorldSnapshot::ignoredLines` counts lines with a known tag that were dropped. A rejected datagram leaves the output snapshot untouched.

Tests: `tests/wire_validation_test.cpp` (each rule), `tests/wire_fuzz_test.cpp` (hostile corpus + seeded mutation fuzzer; every returned
snapshot must satisfy `tests/wire_invariants.h`).

## Other entities (v6, `E` lines)

`E <id> <kind> <x> <y> <z> <w|-> <h|-> <health|-> <label|->` is one entity that is neither a player nor a dropped item: a mob, a projectile, an experience orb.

| Column | Meaning |
|---|---|
| `id` | 0..4294967295: the agent's identity for the object (its identity hash) while it lives, so the overlay can follow one entity from sample to sample. It can repeat after the object is gone; it is never an index |
| `kind` | `0` other living thing (the agent could not place it), `1` hostile, `2` passive, `3` neutral, `4` projectile, `5` experience orb. Anything else drops the line |
| `x y z` | feet position, like `P` and `I` |
| `w h` | hitbox size, `-` unknown (same limits as players) |
| `health` | `0 .. 1e5`, `-` unknown (projectiles and orbs have none) |
| `label` | the class's simple name (`Zombie`), percent-encoded, at most 32 bytes, `-` when empty |

The entity list travels with the item list: a datagram that has an `F 1` line carries both (either may be empty), one without it carries neither and the overlay keeps the previous lists. At most 512 `E` lines are kept per datagram (the rest count in `ignoredLines`), nearest first. An agent writes `E` lines only when the overlay said it reads v6 (`wire=6`); a v5 overlay ignores them anyway (an unknown line). Which kind an entity gets is decided by the agent from its class names; see docs/compatibility.md.

## Inspector rows (v6, `X` lines)

`X <id> <key> <value>` is one row of the entity inspector's answer: `id` is the entity the rows describe (the `E` line id; **0** = the agent's own discovery paths), `key` and `value` are percent-encoded text (at most 40 and 120 bytes; a bare `-` is "nothing", an escaped `%2D` is a dash). Every row of a datagram is about the first row's id (others are dropped and counted in `ignoredLines`); at most 64 are kept. They are sent only with the item / entity list (`F 1`) and only while the overlay's request in the control file is live (docs/ui.md); the Smoother keeps them with the lists, and a list without `X` lines clears them. An agent writes them only at wire 6; an older overlay ignores them as unknown lines.
