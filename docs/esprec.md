# The `.esprec` recording format

An `.esprec` file is the agent's **raw UDP datagrams plus the time each one arrived**, nothing else. Replaying it feeds the
same bytes to the same parser at the same moments, so the overlay (or a test) sees what it saw during the session, without the
game. Implementation: `src/core/EspRec.h`, `src/core/EspRec.cpp`. Tests: `tests/esprec_test.cpp`.

All integers are **little-endian**, fixed width, no padding.

## Layout

```
file   = header record*
```

### Header (32 bytes at format version 1)

| offset | size | field            | meaning |
|-------:|-----:|------------------|---------|
| 0      | 8    | `magic`          | `45 53 50 52 45 43 1A 0A` = `"ESPREC"`, `Ctrl-Z`, `LF` (the PNG trick: text-mode transfers and "is this text?" sniffers damage it visibly) |
| 8      | 2    | `format_version` | `1`. Bumped only for an **incompatible** change |
| 10     | 2    | `header_size`    | bytes from the start of the file to the first record. `32` today; may grow |
| 12     | 4    | `flags`          | none defined; readers ignore unknown bits |
| 16     | 4    | `wire_version`   | `MCRADAR` version of the first datagram (`4`, `5`, ...), `0` = unknown. Informational |
| 20     | 4    | `reserved`       | `0` |
| 24     | 8    | `start_unix_ms`  | wall-clock time (UTC, ms since 1970) when recording started. Informational |

### Record (16 bytes + payload)

| offset | size | field     | meaning |
|-------:|-----:|-----------|---------|
| 0      | 8    | `t_ns`    | arrival time in nanoseconds since the start of the recording, from a monotonic clock. Non-decreasing |
| 8      | 4    | `length`  | payload size in bytes, `0 .. 1 048 576` (a UDP datagram is < 64 KB; larger means corruption) |
| 12     | 4    | `kind`    | `0` = one raw datagram exactly as `recvfrom` returned it. Other values are reserved |
| 16     | n    | `payload` | `length` bytes |

`t_ns` is the **arrival** time at the socket (what the Smoother's fallback clock uses), not the agent's `T` stamp (that one
is inside the payload and is replayed untouched).

## Recording a session

```
mcesp --record session.esprec
```

Every datagram the UDP thread receives is copied into a preallocated 8 MiB ring buffer and written by a separate thread
(`src/core/Recorder.*`): the UDP thread does no allocation, takes no lock and does no file I/O, and if the disk stalls for so long that the
ring fills up, datagrams are **dropped and counted** (shown in the HUD as `REC n (m dropped)` and in the log) rather than slowing the
overlay down. This includes datagrams that the live socket loop would have discarded (newest wins) and datagrams that do not parse
(they are the interesting ones in a bug report). `t_ns` is taken per datagram at `recvfrom` time, a few microseconds earlier than the
arrival stamp the live smoother gets after it has drained the socket. The writer flushes every 250 ms, so a crash or kill loses at
most that much. `--record` cannot be combined with `--demo`.

## Replaying a recording

```
mcesp --replay session.esprec [--replay-speed 0.5] [--replay-loop]
```

The overlay covers the whole monitor (like `--screen`), does not look for Minecraft and does not inject the agent. Keys while it runs:
**F6** pause/resume, **F7** step one datagram while paused, **F8** half speed, **F9** double speed (speed is limited to 0.05x-20x).

**Seeking and bookmarks** (replay keys, fixed like F6-F9):

* **`[`** and **`]`** jump 10 seconds of recording time back / forward (**Shift** + the key: a minute). Running, playback continues from the new place; paused, the frame at the new place is shown. A jump publishes nothing in between, so the item / entity lists on screen are the old ones until the next list in the recording arrives.
* **`B`** marks the current place; **`,`** and **`.`** go to the previous / next mark. Bookmarks are saved next to the recording as `<recording>.esprec.bookmarks.json` - a JSON array of `"<record index> <label>"` strings, at most 200, labels of printable ASCII up to 40 characters (the keyboard adds `mark N`; edit the file to rename them). An entry whose index is past the end of the recording, or that is not in that form, is dropped with a log line and the rest are kept.
* A **progress bar** at the bottom of the screen shows elapsed / total time, the speed, `paused`, and a yellow tick for every bookmark.
The HUD shows `REPLAY n/total  speed  [PAUSED]`.

What is replayed, in `src/core/Replay.*`: every datagram in order, parsed by the same `ParseDatagram` and published by the same
`StreamIngest::Publish` as live data, at its recorded arrival time divided by the speed. Two deliberate differences from live:
datagrams are published one by one (a replay never skips the ones the live "newest wins" socket drain would have skipped), and the
agent's `T` sample stamp is rewritten so that `arrival - T` keeps the recorded transport jitter at 1x and stays consistent at other
speeds and across loops (the smoother derives its clock offset from exactly that difference). A recording that was cut off plays up to its
last complete record. `--replay` cannot be combined with `--demo` or `--record`.

Replay checks neither the session token nor the release version, so recordings made by other releases still play if their wire
version is readable.

## Compatibility rules

A reader for format version 1 must:

* accept `format_version == 1` and refuse `0` and anything newer (`UnsupportedVersion`);
* start reading records at `header_size` (skip header bytes it does not understand); `header_size < 32` is corrupt;
* ignore unknown `flags` bits;
* **skip** records whose `kind` is not `0` (counted, not an error);
* treat `length > 1 048 576` as corruption and stop;
* clamp a `t_ns` that goes backwards to the previous value (counted).

A writer must only append, and must never change the meaning of an existing field within a format version.

There is **no footer and no record count**. A recording that was cut off (crash, kill, full disk) is readable up to its last
complete record; a partial last record is reported as `Truncated` and dropped. Replay treats `Truncated` as a normal end.

## Sizes

About 1.9 KB of framing per second at 120 Hz (16 bytes per datagram) on top of the datagrams, which are a few hundred bytes
to a few KB each (the item list, every ~100 ms, dominates). Expect single-digit MB per minute. There is no compression in
format version 1; a compressed variant would use a `flags` bit or a new `format_version`.

## Inspecting a file

```
xxd -l 64 session.esprec        # magic, version, first record header
```

## Privacy

Datagrams contain player names, UUIDs, coordinates and item data from the game. From wire v5 they also contain the **session token** (`K` line, see `docs/wire-format.md`); it is only valid for the overlay session that
recorded it, so a recording cannot be used to feed a later session. A recording is a record of the session: do not post one publicly without looking at it, and prefer
`--diagnostics`'s redacted output for bug reports.
