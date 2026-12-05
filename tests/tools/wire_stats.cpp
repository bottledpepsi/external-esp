// wire_stats - size, rate, content and parse cost of the agent's datagrams. Not run by ctest.
//   wire_stats <recording.esprec>      statistics of a recording
//   wire_stats --worst                 parse cost of synthetic datagrams filled up to the agent's size cap
// Build in Release for timings. Results and conclusions: docs/transport.md.
#include "EspRec.h"
#include "Wire.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace
{
    struct Dist
    {
        std::vector<double> v;
        void Add(double x) { v.push_back(x); }
        void Print(const char* name, const char* unit)
        {
            if (v.empty()) return;
            std::sort(v.begin(), v.end());
            auto at = [&](double q) { return v[static_cast<size_t>(q * static_cast<double>(v.size() - 1))]; };
            std::printf("%-18s min %.1f  p50 %.1f  p95 %.1f  p99 %.1f  max %.1f %s\n", name, v.front(), at(0.5), at(0.95), at(0.99), v.back(), unit);
        }
    };

    double ParseUs(const std::string& d, WorldSnapshot& out)
    {
        const auto t0 = std::chrono::steady_clock::now();
        const ParseResult r = ParseDatagramEx(d.data(), d.size(), out);
        const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
        return r.status == ParseStatus::Ok ? us : -1;
    }

    // A datagram with 19 other players, then items and/or entities. The byte cap is Snapshot.MAX_BYTES = 56000.
    // kind 0: items up to the byte cap, 1: entities up to the byte cap, 2: the most today's agent sends (48 items, 128 entities).
    std::string Filled(int kind)
    {
        std::string d = "MCRADAR 6\nT 123456789\nS ok\nC 1 65 2 90 0 70 1\nL me 1 64 2 90 0 20 0.6 1.8 -\n";
        for (int i = 0; i < 19; ++i) d += "P player" + std::to_string(i) + " 100.123 64.000 -200.456 90.1 1.2 20 0.6 1.8 -\n";
        d += "F 1\n";
        const std::string ent = " 1 100.123 64.000 -200.456 0.6 1.95 20 Zombie\n";
        const std::string item = "I 100.123 64.000 -200.456 0.25 0.25 64 item.minecraft.diamond_sword sharpness%3A5 -\n";
        if (kind == 2)
        {
            for (int i = 0; i < 48; ++i) d += item;
            for (int i = 0; i < 128; ++i) d += "E " + std::to_string(i) + ent;
            return d;
        }
        for (int i = 0;; ++i)
        {
            const std::string line = kind == 1 ? "E " + std::to_string(i) + ent : item;
            if (d.size() + line.size() > 56000) break;
            d += line;
        }
        return d;
    }
}

int main(int argc, char** argv)
{
    if (argc != 2) { std::fprintf(stderr, "usage: wire_stats <recording.esprec> | --worst\n"); return 2; }
    WorldSnapshot s;
    if (std::strcmp(argv[1], "--worst") == 0)
    {
        for (int kind : {2, 0, 1})
        {
            const std::string d = Filled(kind);
            Dist us;
            for (int i = 0; i < 2000; ++i) us.Add(ParseUs(d, s));
            std::printf("%s: %zu bytes, %zu players, %zu items, %zu entities kept, %u lines ignored\n", kind == 2 ? "agent maximum" : kind == 1 ? "entities to the byte cap" : "items to the byte cap", d.size(), s.players.size(),
                        s.items.size(), s.entities.size(), static_cast<unsigned>(s.ignoredLines));
            us.Print("  parse", "us");
        }
        return 0;
    }
    std::ifstream in(argv[1], std::ios::binary);
    esprec::Reader rd(in);
    esprec::Header h;
    if (!in || rd.ReadHeader(h) != esprec::Status::Ok) { std::fprintf(stderr, "cannot read %s\n", argv[1]); return 1; }
    Dist size, players, items, ents, us;
    uint64_t t = 0, first = 0, last = 0, n = 0, bytes = 0, bad = 0;
    std::string p;
    while (rd.Next(t, p) == esprec::Status::Ok)
    {
        if (n++ == 0) first = t;
        last = t;
        bytes += p.size();
        size.Add(static_cast<double>(p.size()));
        const double c = ParseUs(p, s);
        if (c < 0) { ++bad; continue; }
        us.Add(c);
        players.Add(static_cast<double>(s.players.size()));
        if (s.hasItems) { items.Add(static_cast<double>(s.items.size())); ents.Add(static_cast<double>(s.entities.size())); }
    }
    const double sec = static_cast<double>(last - first) / 1e9;
    std::printf("%llu datagrams (%llu unreadable), %.2f s, %.1f packets/s, %.1f KiB/s, wire v%u\n", static_cast<unsigned long long>(n), static_cast<unsigned long long>(bad), sec,
                sec > 0 ? static_cast<double>(n - 1) / sec : 0, sec > 0 ? static_cast<double>(bytes) / 1024 / sec : 0, static_cast<unsigned>(h.wireVersion));
    size.Print("size", "bytes");
    players.Print("players", "");
    items.Print("items per list", "");
    ents.Print("entities per list", "");
    us.Print("parse", "us");
    return 0;
}
