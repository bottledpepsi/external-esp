// NullCanvas.h - the backend that draws nothing and allocates nothing: it only counts calls. For the allocation test and the benchmark.
#pragma once
#include "Canvas.h"

class NullCanvas final : public Canvas
{
public:
    long calls = 0;
    void Line(float, float, float, float, Col, float) override { ++calls; }
    void Rect(float, float, float, float, Col, float) override { ++calls; }
    void FillRect(float, float, float, float, Col) override { ++calls; }
    void RRect(float, float, float, float, float, Col, float) override { ++calls; }
    void FillRRect(float, float, float, float, float, Col) override { ++calls; }
    void Circle(float, float, float, Col, float) override { ++calls; }
    void FillCircle(float, float, float, Col) override { ++calls; }
    void FillTriangle(float, float, float, float, float, float, Col) override { ++calls; }
    void DrawImage(const Image&, float, float, float, float, float) override { ++calls; }
    void PushClip(float, float, float, float) override { ++calls; }
    void PopClip() override { ++calls; }
    void Text(const std::string&, float, float, Font, Col, bool) override { ++calls; }
    void TextCentered(const std::string&, float, float, Font, Col, bool) override { ++calls; }
    void TextRight(const std::string&, float, float, Font, Col, bool) override { ++calls; }
    float TextWidth(const std::string& s, Font) override { ++calls; return 6.f * static_cast<float>(s.size()); }
};
