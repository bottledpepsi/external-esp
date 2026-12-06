// Version.h - the release version and the build id. The version comes from the VERSION file in the repository root: CMake and build-all.bat
// pass it as ESP_VERSION; a hand-written g++ line without it reports "unknown". ESP_BUILD is `git describe` at CMake configure time
// (re-run cmake to refresh it) and may be empty.
#pragma once
#include <string>

#ifndef ESP_VERSION
#define ESP_VERSION "unknown"
#endif
#ifndef ESP_BUILD
#define ESP_BUILD ""
#endif

inline constexpr const char* kEspVersion = ESP_VERSION;
inline constexpr const char* kEspBuild = ESP_BUILD;

// "0.1.0", or "0.1.0 (build 1a2b3c4-dirty)" when the build id is known.
inline std::string EspVersionText()
{
    std::string s = kEspVersion;
    if (*kEspBuild) s += std::string(" (build ") + kEspBuild + ")";
    return s;
}
