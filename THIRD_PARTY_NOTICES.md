# Third-party notices

## Libraries
There are no third-party C++ or Java libraries in the source tree (docs/dependencies.md). The files under
`agent/test/src/com/mojang/` and `agent/test/src/it/unimi/` are small stand-ins written for the tests; they reuse package and class
names because the agent looks for those names, and contain no code from those projects.

## What a built `mcesp.exe` contains
A binary built with MinGW-w64 statically links parts of its toolchain:

| Component | License (see the toolchain's own license files, which are authoritative) |
|---|---|
| libgcc, libstdc++ (GCC) | GPL v3 with the GCC Runtime Library Exception |
| MinGW-w64 runtime | MinGW-w64 runtime license (permissive) |
| winpthreads | permissive (MIT and BSD style notices) |

The release zip carries the winpthreads license file from the toolchain that built it, in `licenses/`. If `libwinpthread-1.dll` is
shipped beside the exe, the same notice applies to it. Windows system libraries are used, not redistributed. No Java runtime is
redistributed.

## Online services (not bundled)
For friends' skin faces the overlay contacts Mojang's API and session servers and Crafatar. Their terms apply to that use.

## Minecraft
Information, not legal advice. "Minecraft" is a trademark of Microsoft / Mojang. This project is not affiliated with, endorsed by or
approved by Mojang or Microsoft, and ships no Minecraft code or assets. The Minecraft End User License Agreement and usage guidelines
govern what you may do with the game, including loading other code into it; read them yourself. Servers have their own rules. This
project is meant for single-player worlds and LAN worlds between accounts you own.
