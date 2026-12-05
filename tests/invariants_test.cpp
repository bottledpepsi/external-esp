// invariants_test - properties that must hold for any input the wire parser accepts, including hostile sample stamps:
//   Wire      a parsed snapshot satisfies wire_invariants.h
//   Smoother  its output is finite, and a pose predicted from finite samples stays finite; extreme T stamps are not undefined behaviour
#include "Smoother.h"
#include "Wire.h"
#include "wire_invariants.h"
#include <cmath>
#include <cstdio>
#include <string>

static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)

int main()
{
    using namespace std::chrono_literals;
    const char* stamps[] = {"0", "1", "-1", "9223372036854775807", "-9223372036854775808", "123456789", "-9000000000000000000", "9000000000000000000"};
    Smoother sm;
    auto t = Smoother::Clock::time_point(1000s);
    int n = 0;
    for (int round = 0; round < 3; ++round)
        for (const char* stamp : stamps)
        {
            const std::string d = std::string("MCRADAR 6\nT ") + stamp + "\nC 1 65 2 " + std::to_string(n % 360) + " 5 70 1\nL me 1 64 2 90 0 20 0.6 1.8 -\nP bob " +
                                  std::to_string(n) + " 64 5 0 0 20 0.6 1.8 -\n";
            WorldSnapshot s;
            CHECK(ParseDatagramEx(d.data(), d.size(), s).status == ParseStatus::Ok);
            CHECK(s.hasSampleTime);
            CHECK(wire_inv::Violation(s).empty());
            s.seq = static_cast<uint64_t>(++n);
            s.arrived = t += 8ms;
            sm.Push(s);
            const WorldSnapshot out = sm.Predict(t + 4ms, true);
            CHECK(std::isfinite(out.camera.pos.x) && std::isfinite(out.camera.yawDeg) && std::isfinite(out.camera.pitchDeg));
            CHECK(out.players.size() == 1 && std::isfinite(out.players[0].pos.x));
            CHECK(std::isfinite(sm.Stats().ageMs) && std::isfinite(sm.Stats().jitterMs));
        }
    std::printf(fails ? "%d failure(s)\n" : "ok\n", fails);
    return fails != 0;
}
