// Paths.cpp - the Windows / host-test halves of Paths.h.
#include "Paths.h"
#ifdef _WIN32
#include "Platform.h"
#endif

std::filesystem::path AppDir()
{
#ifdef _WIN32
    wchar_t buf[MAX_PATH * 2] = {};
    DWORD n = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(sizeof buf / sizeof buf[0]));
    return std::filesystem::path(std::wstring(buf, n)).parent_path();
#else
    return std::filesystem::current_path(); // host-side unit tests
#endif
}

namespace paths
{
    // %<envVar>%\external-esp, or `fallback` when the variable is not set (a stripped-down environment: services, some test runners).
    std::filesystem::path UserFolder(const wchar_t* envVar, const std::filesystem::path& fallback)
    {
#ifdef _WIN32
        wchar_t buf[MAX_PATH * 2] = {};
        const DWORD n = GetEnvironmentVariableW(envVar, buf, static_cast<DWORD>(sizeof buf / sizeof buf[0]));
        if (n > 0 && n < sizeof buf / sizeof buf[0]) return std::filesystem::path(std::wstring(buf, n)) / kAppFolderName;
#else
        (void)envVar;
#endif
        return fallback;
    }
} // namespace paths

std::filesystem::path ConfigDir()
{
    if (!paths::ConfigDirOverride().empty()) return paths::ConfigDirOverride();
#ifdef _WIN32
    return paths::UserFolder(L"APPDATA", AppDir());
#else
    return AppDir();
#endif
}
