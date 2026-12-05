// Check.h - one way to handle "this should not happen" (docs/architecture.md, "Errors and invariants").
//
//   ESP_INVARIANT(cond, "what")   a programming error. Debug builds stop (assert); release builds log it once per call site and
//                                 evaluate to false, so the caller degrades:  if (!ESP_INVARIANT(p, "no player")) return;
//   ESP_ERROR_ONCE(fmt, ...)      an expected failure (a system call, a bad file) on a path that runs every frame or datagram:
//                                 logged the first time only.
#pragma once
#include "Logger.h"
#include <atomic>
#include <cassert>

#define ESP_ERROR_ONCE(...)                                                  \
    do                                                                       \
    {                                                                        \
        static std::atomic<bool> esp_logged_{false};                         \
        if (!esp_logged_.exchange(true)) LOG_ERROR(__VA_ARGS__);             \
    } while (0)

#define ESP_INVARIANT(cond, what)                                                                      \
    ([&]() -> bool {                                                                                   \
        if (cond) return true;                                                                         \
        ESP_ERROR_ONCE("invariant broken at %s:%d: %s (logged once)", __FILE__, __LINE__, what);       \
        assert(!"ESP_INVARIANT");                                                                      \
        return false;                                                                                  \
    }())
