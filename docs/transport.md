# Transport review: is text over loopback UDP enough?

**Yes, on these numbers. No new encoding, delta scheme or shared memory was built.**

Measured with `tests/tools/wire_stats` (Release build, Linux g++ 13.3, 2-core Xeon VM). None of this was measured on Windows, and the
recording is the **synthetic** one (a modelled session, wire v4, 3 players, no items), not a capture from Minecraft.

## `tests/data/synthetic_walk.esprec` (1440 datagrams, 12 s)

| | value |
|---|---|
| packets per second | 120.0 |
| throughput | 57.3 KiB/s |
| datagram size | 487-491 bytes |
| parse time | p50 1.9 us, p99 2.2 us, max 42 us |

Other encoder outputs in the tests: `crowd_v4.dgram` (60 items) is 7.9 KB.

## Large datagrams (`wire_stats --worst`, 19 other players, 2000 parses each)

| datagram | bytes | parse p50 | p99 | max |
|---|---|---|---|---|
| the most today's agent sends (48 items, 128 entities) | 11603 | 56 us | 77 us | 120 us |
| items up to the byte cap (652; the agent never sends this many) | 55921 | 328 us | 361 us | 606 us |
| entities up to the byte cap (512 kept; never sent either) | 55995 | 175 us | 199 us | 216 us |

## Reading

* Size: the agent's item (48) and entity (128) caps keep a full list near 12 KB with these line lengths. Its hard cap is 56000 bytes and a
  UDP payload may be 65507. Long enchantment or tag text makes lines longer than the ones used here.
* Cost: lists go out at most 10 times a second. At 56 us each that is under 1 ms per second, on the receive thread, not the render thread.
* Loopback does not fragment at an Ethernet MTU the way a network would.

## When to look again

If the item or entity caps are raised several-fold, if real recordings show datagrams above about 30 KB, or if parse time on the target
PC is near a millisecond. Run `wire_stats` on a `mcesp --record` capture first. A wire change would then need a version bump, v1-v6 parsing
kept, fuzz and golden tests, and the jar and exe rebuilt together.
