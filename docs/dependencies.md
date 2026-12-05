# Dependencies

There are no third-party C++ libraries. The agent needs only a JDK.

| target | needs |
|---|---|
| `esp_core` | the C++20 standard library, threads |
| `esp_platform` | `esp_core`; on Windows `bcrypt` |
| `esp_app` | `esp_core`; some files have Windows branches |
| `mcesp` | `d2d1 dwrite dwmapi winmm gdi32 user32 ws2_32 winhttp windowscodecs ole32 uuid bcrypt` (`CMakeLists.txt`; keep `build-all.bat` and the README line in step) |

Loaded at run time, so a missing one is not a link error:

* `d3d11.dll`, `dcomp.dll`, `dxgi.dll` (GPU renderer, `Gfx.cpp`). The GPU code is compiled only if `__has_include` finds `d2d1_1.h`,
  `d3d11.h`, `dxgi1_3.h` and `dcomp.h` (`Gfx.h`); otherwise, or if loading fails, the GDI path is used.
* Optional Windows functions looked up with `GetProcAddress` in `DpiInfo.cpp`, `WindowTracker.cpp`, `SysInfo.cpp`, `PacingTestApp.cpp`.

MinGW runtime: `-static-libgcc -static-libstdc++`, not `-static` (option `ESP_STATIC`, off by default). `libwinpthread` is linked
statically when the toolchain can (`ESP_STATIC_WINPTHREAD`, on by default); otherwise `libwinpthread-1.dll` is copied next to the exe.
