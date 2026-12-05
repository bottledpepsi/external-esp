// RecordingCanvas.h - the recording backend of Canvas for the host tests: text is 6 px per character, and calls are logged for the test to
// read. Nothing is drawn.
#pragma once
#include "Canvas.h"
#include <string>
#include <vector>

struct TextCall
{
    std::string text;
    float x, y; // y = the top of the line; x = the centre (TextCentered) or the left edge (Text)
    Font font;
    Col col;
};

class RecordingCanvas final : public Canvas
{
public:
    std::vector<TextCall> texts;
    int lines = 0, rects = 0, images = 0;
    struct Seg { float x0, y0, x1, y1; Col col; };
    struct Disc { float x, y, r; Col col; };
    struct Box { float x, y, w, h; };
    std::vector<Col> rectCols; // the color of every Rect() outline, in call order
    std::vector<Seg> segs; // every Line(): where, and in what color
    std::vector<Disc> discs; // every FillCircle()
    struct Fill { float x, y, w, h; Col col; };
    std::vector<Fill> fills; // every FillRect()
    std::vector<Box> panels; // every FillRRect() (the radar's background, labels' plates ...)

    void Line(float x0, float y0, float x1, float y1, Col c, float = 1.f) override { ++lines; segs.push_back({x0, y0, x1, y1, c}); }
    void Rect(float, float, float, float, Col c, float = 1.f) override { ++rects; rectCols.push_back(c); }
    void FillRect(float x, float y, float w, float h, Col c) override { ++rects; fills.push_back({x, y, w, h, c}); }
    void RRect(float, float, float, float, float, Col, float = 1.f) override { ++rects; }
    void FillRRect(float x, float y, float w, float h, float, Col) override { ++rects; panels.push_back({x, y, w, h}); }
    void Circle(float, float, float, Col, float = 1.f) override { ++rects; }
    void FillCircle(float x, float y, float r, Col c) override { ++rects; discs.push_back({x, y, r, c}); }
    void FillTriangle(float, float, float, float, float, float, Col) override { ++rects; }
    void DrawImage(const Image&, float, float, float, float, float = 1.f) override { ++images; }
    void PushClip(float, float, float, float) override {}
    void PopClip() override {}
    void Text(const std::string& s, float x, float y, Font f, Col c, bool = false) override { texts.push_back({s, x, y, f, c}); }
    void TextCentered(const std::string& s, float cx, float y, Font f, Col c, bool = false) override { texts.push_back({s, cx, y, f, c}); }
    void TextRight(const std::string& s, float rx, float y, Font f, Col c, bool = false) override { texts.push_back({s, rx, y, f, c}); }
    float TextWidth(const std::string& s, Font) override { return 6.f * static_cast<float>(s.size()); }
};
