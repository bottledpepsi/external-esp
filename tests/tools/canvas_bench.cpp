// canvas_bench - what does the virtual call of the Canvas interface cost per primitive? Not run by ctest.
// Build in Release:  cmake -S tests -B build/bench -DCMAKE_BUILD_TYPE=Release && cmake --build build/bench --target canvas_bench
#include "canvas_bench.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

int main()
{
    constexpr int kCalls = 20'000'000, kRuns = 9;
    DirectSink d;
    VirtualSink& v = MakeVirtualSink();
    auto time = [&](auto&& call)
    {
        std::vector<double> ns;
        for (int r = 0; r < kRuns; ++r)
        {
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < kCalls; ++i) call(static_cast<float>(i & 1023));
            ns.push_back(std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / kCalls);
        }
        std::sort(ns.begin(), ns.end());
        return ns[kRuns / 2];
    };
    const double a = time([&](float x) { d.Line(x, x, x, x, Col{}, 1.f); });
    const double b = time([&](float x) { v.Line(x, x, x, x, Col{}, 1.f); });
    std::printf("direct  %.3f ns/call\nvirtual %.3f ns/call\n", a, b);
    std::printf("difference for 5000 primitives per frame: %.2f us of a 3846 us frame (260 Hz)\n", (b - a) * 5000 / 1000);
    std::printf("(checksum %g %g)\n", static_cast<double>(d.out), static_cast<double>(VirtualOut(v)));
}
