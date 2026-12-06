# Threads and hand-offs

Two corrections to the usual picture: there is **no separate UI thread** (the overlay's window, input, config UI, smoother and renderer all
run on the main thread), and there is **no logger thread** (`elog::Write` formats, prints and flushes on the calling thread under a mutex,
so a slow console or disk delays whoever logs; do not log per frame or per datagram).

| thread | owner | does | talks to others through |
|---|---|---|---|
| main (UI + render) | `EspOverlay` | window messages, `ConfigUi`, `Smoother`, `EspRenderer`, `Gfx`, settings files | everything below |
| UDP receive | `UdpListener` | recv, parse, authenticate, version and number checks, `Recorder::Record` | `StreamIngest`: immutable snapshot, `shared_ptr` swapped under a mutex; atomics for counters |
| replay (instead of UDP) | `ReplayDriver` | `ReplayPlayer::Pump` | same `StreamIngest`; atomic requests and positions |
| recorder writer | `Recorder` | drains the ring to the file | single-producer single-consumer ring, `head_` / `tail_` acquire-release |
| attach helper watcher | `AgentInjector` | runs the Java attach helper | atomics; `msg_` under a mutex; `cfg_` is not changed after construction |
| avatar fetch | `SkinCache` | HTTP, PNG decode | queue and map under a mutex; images are immutable `shared_ptr` |
| console control handler | Windows | asks the overlay to exit and waits | `exitflow::ExitRequest` (atomic, condition variable) |

## Rules

* One producer per `StreamIngest`. `SetAuth`, `SetExpectedVersion` and `SetSeqCheck` are called before that producer starts.
* While a `ReplayDriver` runs, the `ReplayPlayer` belongs to it. The main thread reads only what `Load` fixed (`Count`, `DurationNs`,
  `TimeNsOf`) and the driver's atomics.
* The recorder outlives the listener; the listener stops first.
* A published `WorldSnapshot` is never modified.
* Time: core decisions take an `espclock::NowFn` or an explicit time point (`StreamIngest`, `ReplayDriver`, `Settings`, `DemoSource`).

## Race review (Phase 5)

The portable hand-offs ran under ThreadSanitizer (`-DESP_SANITIZE=thread`, `ESP_STRESS_SECONDS=8`, Linux g++ 13.3): no report. The
Windows-only threads (`UdpListener`'s socket loop, `AgentInjector`, `SkinCache`) were reviewed by reading only, because they cannot be
built here; no race was found that way, which is weaker evidence. One note: `std::localtime` is called without a shared lock in
`ConfigStore.cpp` and `DiagnosticsApp.cpp` as well as in the logger. The Windows C runtime keeps that buffer per thread, so it was left alone.
