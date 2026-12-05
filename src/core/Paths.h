// Paths.h - where things live.
//   AppDir()    : the folder of the executable (the jar, the logs, libwinpthread-1.dll).
//   ConfigDir() : the per-user settings folder - %APPDATA%\external-esp - with esp_config.json, friends.json and profiles\.
//                 The folder name is ONE constant (paths::kAppFolderName); change it here and nowhere else.
// Declarations only, so that portable code can ask for a folder without seeing windows.h. Implemented in platform/Paths.cpp.
#pragma once
#include <filesystem>
#include <string>

std::filesystem::path AppDir();

namespace paths
{
    // The folder under %APPDATA% (and %LOCALAPPDATA%) that belongs to this program.
    inline constexpr const char* kAppFolderName = "external-esp";

    // Tests (and nothing else) point the config folder somewhere else with this.
    inline std::filesystem::path& ConfigDirOverride()
    {
        static std::filesystem::path p;
        return p;
    }

    // %<envVar>%\external-esp, or `fallback` when the variable is not set (a stripped-down environment: services, some test runners).
    std::filesystem::path UserFolder(const wchar_t* envVar, const std::filesystem::path& fallback);
} // namespace paths

// %APPDATA%\external-esp (the folder is created by whoever writes into it, see ConfigStore / EnsureConfigDir).
// Off Windows (the host-side tests) it is the current directory, so a test that runs in an empty folder sees an empty config folder.
std::filesystem::path ConfigDir();
