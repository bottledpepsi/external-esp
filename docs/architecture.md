# Architecture

```
src/core/       portable C++20: data model, camera math, wire format, ingest, smoothing, config, record/replay   -> esp_core
src/platform/   the operating-system calls the core needs (Windows and host-test variants)                       -> esp_platform
src/            app logic that also builds on a test host                                                         -> esp_app
                the Windows overlay (windows, renderer, sockets, process attach)                                  -> mcesp
```

`cmake/EspCore.cmake` defines the two libraries for both builds: `CMakeLists.txt` (the Windows overlay) and `tests/CMakeLists.txt`
(any C++20 compiler; CI runs it on Linux, also under ASan+UBSan and TSan).

## Modules
| Part | Where | Does |
|---|---|---|
| Java agent | `agent/src/mcradar/` | `Attach` loads it; `Probe` and the scanners find players, camera, items and entities by structure; `Snapshot` encodes one datagram |
| Receive | `src/UdpListener.*`, `src/core/StreamIngest.*`, `src/core/Wire.*` | loopback socket, parse, token, version and sequence checks, publish |
| Smooth | `src/core/Smoother.h`, `src/core/EntityTracker.h`, `src/core/DeathTracker.h` | a pose for every rendered frame (docs/tuning.md) |
| Camera | `src/core/Camera.h` | world to screen |
| Draw | `src/EspRenderer.*`, `src/ConfigUi.*` -> `Canvas` -> `src/Gfx.*` | boxes, labels, minimap, settings window |
| Run | `src/main.cpp`, `src/EspOverlay.*`, `src/AgentSupervisor.*`, `src/AgentInjector.*` | options, window, frame loop, finding the game and attaching |
| Record | `src/core/Recorder.*`, `src/core/Replay.*`, `src/core/EspRec.*` | docs/esprec.md |

## Data flow
1. The agent samples the game (default 120 Hz), stamps the sample (`System.nanoTime`) and sends one datagram to `127.0.0.1:47615`.
   Items and other entities are polled less often, after the send, and travel in datagrams marked `F 1`.
2. The UDP thread drains the socket. Each datagram is parsed and checked (token, then release version, then sequence number); only the
   newest valid one of a drain is published, as an immutable snapshot swapped under a mutex.
3. Each frame the main thread waits for the swap chain (GPU), takes the newest snapshot, pushes it into the `Smoother` if it is new,
   and asks for the pose at "now" (`PredictInto`).
4. The camera comes from the agent's exact pose and FOV, or is rebuilt from the local player's eye and angles.
5. `EspRenderer` and `ConfigUi` draw through `Canvas`; `Gfx` presents.

Threads and hand-offs: docs/threading.md.

## The dependency rule

A file in `src/core` includes only C++ standard headers (`<name>`) and other `src/core` headers (`"Name.h"`). No `windows.h`, d3d, dcomp,
d2d, sockets or POSIX headers, directly or through a header outside the core. `cmake/check_core_includes.cmake` runs as part of building
`esp_core` and as the `core_rule` test, so a violation fails the build.

Where the core needs the operating system it declares a function in a core header and `src/platform` implements it (folders, the random
generator, crash-safe file replacement). The two libraries therefore link to each other.

The rule is about headers. It does not make `src/platform` portable by itself, and it does not check what a standard header drags in.

## Drawing

`EspRenderer` and `ConfigUi` draw only through `Canvas` (`src/core/Canvas.h`). `Gfx` is the overlay's implementation and holds both
Direct2D backends (GPU and GDI, chosen at run time). `tests/RecordingCanvas.h` is the recording backend for tests. Frame lifecycle
(`Begin`/`End`/`Present`/pacing) is not part of `Canvas`; only `EspOverlay` uses it, on `Gfx` directly.

### What the interface costs

`tests/tools/canvas_bench` (Release, Linux g++ 13.3, 2-core Xeon VM, five invocations): a direct call 1.27-1.45 ns, the virtual call
1.31-1.58 ns. For 5000 primitives that is 0.2-0.7 us out of a 3846 us frame at 260 Hz, so nothing was devirtualised. It does not
include Direct2D's own work, and it was not measured on Windows.

## Errors and invariants

New code uses `src/core/Check.h`: `ESP_INVARIANT` for programming errors (assert in debug, logged once and degraded in release) and
`ESP_ERROR_ONCE` for failures on per-frame or per-datagram paths. Untrusted input is not an invariant: the wire parser keeps counting and
dropping it. So far only the two GDI surface errors in `Gfx.cpp`, which could repeat every frame, were converted; other older checks are
unchanged.
