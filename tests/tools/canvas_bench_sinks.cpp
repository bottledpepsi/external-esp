#include "canvas_bench.h"

void DirectSink::Line(float x1, float y1, float x2, float y2, Col c, float thick) { out = x1 + y1 + x2 + y2 + c.a + thick; }

namespace
{
    struct Impl final : VirtualSink
    {
        DirectSink s;
        void Line(float x1, float y1, float x2, float y2, Col c, float thick) override { s.Line(x1, y1, x2, y2, c, thick); }
    };
}
VirtualSink& MakeVirtualSink() { static Impl i; return i; }
float VirtualOut(VirtualSink& v) { return static_cast<Impl&>(v).s.out; }
