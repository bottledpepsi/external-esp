// Clock.h - the time source, as a parameter. Everything in the core that asks "what time is it?" for its own decisions takes a NowFn, so that
// tests and replay can drive it. An empty NowFn means std::chrono::steady_clock.
#pragma once
#include <chrono>
#include <functional>
#include <utility>

namespace espclock
{
    using Clock = std::chrono::steady_clock;
    using NowFn = std::function<Clock::time_point()>;

    inline NowFn OrSteady(NowFn f) { return f ? std::move(f) : NowFn([] { return Clock::now(); }); }
}
