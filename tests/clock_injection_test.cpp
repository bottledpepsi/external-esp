// clock_injection_test - the settings save debounce, the replay driver and the demo source follow an injected clock, not the real one.
#include "Demo.h"
#include "EspConfig.h"
#include "Replay.h"
#include <atomic>
#include <cstdio>
#include <string>
#include <thread>

static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)

int main()
{
    using namespace std::chrono_literals;
    std::atomic<long long> ms{1000000};
    const espclock::NowFn now = [&] { return espclock::Clock::time_point(std::chrono::milliseconds(ms.load())); };

    {
        Settings s;
        s.SetClock(now);
        s.RequestSave();
        const auto t0 = now();
        CHECK(!s.SaveIfDue(t0 + 100ms, 500ms)); // still changing
        ms += 2900;
        s.RequestSave();
        CHECK(!s.SaveIfDue(t0 + 2950ms, 500ms));
        CHECK(s.SaveIfDue(t0 + 3000ms, 500ms)); // never unsaved for over 3 s
        s.RequestSave();
        CHECK(s.SaveIfDue(now() + 500ms, 500ms)); // quiet long enough
    }
    {
        DemoSource d(now);
        const float a = d.Tick().local.yawDeg;
        std::this_thread::sleep_for(30ms);
        CHECK(d.Tick().local.yawDeg == a); // real time passed, ours did not
        ms += 1000;
        CHECK(d.Tick().local.yawDeg != a);
    }
    {
        ReplayPlayer p;
        std::string err;
        CHECK(p.Load(std::string(ESP_TEST_DATA_DIR) + "/synthetic_walk.esprec", &err));
        StreamIngest in(now);
        in.SetSeqCheck(false);
        ReplayDriver drv(p, in, now);
        drv.Start();
        auto waitFor = [&](size_t n) { for (int i = 0; i < 2000 && drv.Position() < n; ++i) std::this_thread::sleep_for(1ms); };
        waitFor(1);
        std::this_thread::sleep_for(100ms);
        const size_t frozen = drv.Position();
        CHECK(frozen == 1); // the clock stands still: only the datagram at time zero
        ms += 1000;
        waitFor(100);
        std::this_thread::sleep_for(50ms);
        const size_t after = drv.Position();
        CHECK(after >= 115 && after <= 125); // one second of a 120 Hz recording
        drv.Stop();
    }
    std::printf(fails ? "%d failure(s)\n" : "ok\n", fails);
    return fails != 0;
}
