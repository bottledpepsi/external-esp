// Every ```wire vN block in docs/wire-format.md must parse as version N with no ignored line.
#include "Wire.h"
#include <cstdio>
#include <fstream>
#include <string>

int main()
{
    std::ifstream f(ESP_WIRE_DOC);
    if (!f) { std::puts("cannot open the wire document"); return 1; }
    std::string line, block;
    int want = 0, seen = 0, bad = 0;
    while (std::getline(f, line))
    {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!want && line.rfind("```wire v", 0) == 0) { want = std::stoi(line.substr(9)); block.clear(); }
        else if (want && line == "```")
        {
            WorldSnapshot s;
            const ParseResult r = ParseDatagramEx(block.data(), block.size(), s);
            if (r.status != ParseStatus::Ok || r.version != want || s.ignoredLines != 0)
            {
                std::printf("example v%d: status %d, version %d, ignored %u\n", want, static_cast<int>(r.status), r.version, static_cast<unsigned>(s.ignoredLines));
                ++bad;
            }
            if (want == 2 && !(s.localValid && s.local.pitchValid && s.local.healthValid)) ++bad;
            if (want == 3 && !(s.camera.valid && s.local.sizeValid && s.items.size() == 1)) ++bad;
            if (want == 5 && !(s.hasWireSeq && !s.token.empty() && s.agentVersion == "0.1.0")) ++bad;
            if (want == 6 && !(s.entities.size() == 1 && s.hasItems)) ++bad;
            ++seen;
            want = 0;
        }
        else if (want) block += line + "\n";
    }
    std::printf("%d examples, %d problems\n", seen, bad);
    return seen == 6 && bad == 0 ? 0 : 1;
}
