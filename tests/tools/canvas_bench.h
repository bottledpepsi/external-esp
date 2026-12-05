// The two call shapes canvas_bench compares. The methods live in another translation unit, as Gfx's do for EspRenderer.
#pragma once
#include "Canvas.h"

struct DirectSink
{
    volatile float out = 0; // a store with no dependency chain between calls, so the call itself is not hidden
    void Line(float x1, float y1, float x2, float y2, Col c, float thick);
};

class VirtualSink
{
public:
    virtual ~VirtualSink() = default;
    virtual void Line(float x1, float y1, float x2, float y2, Col c, float thick) = 0;
};
VirtualSink& MakeVirtualSink();
float VirtualOut(VirtualSink&);
