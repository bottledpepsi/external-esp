// canvas_alloc_test - drawing through Canvas& allocates nothing in steady state: the interface itself, and a world of players with short
// names drawn by EspRenderer after the smoother's PredictInto().
#include "EspRenderer.h"
#include "NullCanvas.h"
#include "Smoother.h"
#include <cstdio>
#include <cstdlib>
#include <new>

static bool g_count = false;
static long g_allocs = 0;
[[gnu::noinline]] void* operator new(size_t n) { if (g_count) ++g_allocs; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
[[gnu::noinline]] void operator delete(void* p) noexcept { std::free(p); }
[[gnu::noinline]] void operator delete(void* p, size_t) noexcept { std::free(p); }

int main()
{
    using namespace std::chrono_literals;
    WorldSnapshot w;
    w.localValid = true;
    w.local.name = "me";
    for (int i = 0; i < 20; ++i)
    {
        PlayerState p;
        p.name = "p" + std::to_string(i);
        p.pos = {(i - 10) * 1.5, 0, 15.0 + i};
        p.sizeValid = true;
        p.healthValid = true;
        p.health = 17;
        w.players.push_back(p);
    }
    Camera cam;
    cam.eye = {0, 1.62, 0};
    cam.fovYDeg = 70;
    cam.w = 1920;
    cam.h = 1080;
    cam.Update();

    Smoother sm;
    w.seq = 1;
    w.arrived = Smoother::Clock::time_point(1s);
    sm.Push(w);
    Settings s;
    EspRenderer r;
    NullCanvas null;
    Canvas& g = null;
    WorldSnapshot out;
    auto frame = [&](int i)
    {
        sm.PredictInto(w.arrived + i * 1ms, true, out);
        r.DrawWorld(g, s, cam, out);
        r.DrawMinimap(g, s, cam, out, 1920, 1080);
    };
    for (int i = 0; i < 50; ++i) frame(i);
    null.calls = 0;
    g_count = true;
    for (int i = 50; i < 2050; ++i) frame(i);
    g_count = false;
    std::printf("canvas calls per frame: %ld, allocations in 2000 frames: %ld\n", null.calls / 2000, g_allocs);
    if (null.calls < 2000 * 20 || g_allocs != 0) { std::printf("FAIL\n"); return 1; }
    return 0;
}
