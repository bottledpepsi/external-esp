// The release-version handshake: the agent's V line against the overlay's VERSION.
#include "StreamIngest.h"
#include <cstdio>
#include <string>

#define CHECK(c) do { if (!(c)) { std::printf("FAILED line %d: %s\n", __LINE__, #c); return 1; } } while (0)

static bool Feed(StreamIngest& in, const std::string& d) { return in.OnDatagram(d.data(), d.size()); }

int main()
{
    const std::string same = "MCRADAR 4\nV 0.1.0\nS ok\n", other = "MCRADAR 4\nV 0.2.0\nS ok\n", none = "MCRADAR 4\nS ok\n";
    const auto t0 = StreamIngest::Clock::time_point(std::chrono::seconds(100));
    {
        StreamIngest in([t0] { return t0; });
        in.SetExpectedVersion("0.1.0");
        CHECK(!Feed(in, other) && !Feed(in, none));
        CHECK(in.VersionMismatches() == 2 && in.PacketCount() == 0 && in.RejectedCount() == 2);
        CHECK(in.ProtocolProblem(t0).find("this overlay is 0.1.0") != std::string::npos);
        CHECK(in.ProtocolProblem(t0).find("without a version") != std::string::npos); // the latest one
        CHECK(in.ProtocolProblem(t0 + std::chrono::seconds(10)).empty()); // old news
        CHECK(Feed(in, same) && in.PacketCount() == 1 && in.ProtocolProblem(t0).empty());
    }
    for (const char* off : {"", "unknown"})
    {
        StreamIngest in;
        in.SetExpectedVersion(off);
        CHECK(Feed(in, other) && Feed(in, none) && in.VersionMismatches() == 0);
    }
    {
        WorldSnapshot s;
        const std::string bad = "MCRADAR 4\nV 0.1.0 junk\n", longer = "MCRADAR 4\nV " + std::string(33, '1') + "\n";
        CHECK(ParseDatagram(bad.data(), bad.size(), s) && s.agentVersion.empty() && s.ignoredLines == 1);
        CHECK(ParseDatagram(longer.data(), longer.size(), s) && s.agentVersion.empty());
    }
    std::puts("version handshake ok");
    return 0;
}
