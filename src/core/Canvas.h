// Canvas.h - the drawing interface EspRenderer and ConfigUi draw through. Gfx (Direct2D, either backend) implements it for the overlay;
// tests/RecordingCanvas.h and tests/NullCanvas.h implement it without Windows. Coordinates are screen pixels.
#pragma once
#include "Image.h"
#include <string>

struct Col
{
    float r = 1, g = 1, b = 1, a = 1;
    Col with(float alpha) const { return {r, g, b, alpha}; }
};

enum class Font { Name10, Name13, Name17, Ui, UiSmall, UiBold, Hint, Count };

class Canvas
{
public:
    virtual ~Canvas() = default;

    // ---- primitives ----
    virtual void Line(float x1, float y1, float x2, float y2, Col c, float thick = 1.f) = 0;
    virtual void Rect(float x, float y, float w, float h, Col c, float thick = 1.f) = 0;
    virtual void FillRect(float x, float y, float w, float h, Col c) = 0;
    virtual void RRect(float x, float y, float w, float h, float r, Col c, float thick = 1.f) = 0;
    virtual void FillRRect(float x, float y, float w, float h, float r, Col c) = 0;
    virtual void Circle(float x, float y, float r, Col c, float thick = 1.f) = 0;
    virtual void FillCircle(float x, float y, float r, Col c) = 0;
    virtual void FillTriangle(float x1, float y1, float x2, float y2, float x3, float y3, Col c) = 0;
    // A premultiplied-BGRA image scaled to (x,y,w,h), nearest-neighbour.
    virtual void DrawImage(const Image& img, float x, float y, float w, float h, float opacity = 1.f) = 0;
    virtual void PushClip(float x, float y, float w, float h) = 0;
    virtual void PopClip() = 0;

    // ---- text (UTF-8). Left-aligned at x, centered on x, or right-aligned to x. ----
    virtual void Text(const std::string& s, float x, float y, Font f, Col c, bool shadow = false) = 0;
    virtual void TextCentered(const std::string& s, float cx, float y, Font f, Col c, bool shadow = false) = 0;
    virtual void TextRight(const std::string& s, float rx, float y, Font f, Col c, bool shadow = false) = 0;
    virtual float TextWidth(const std::string& s, Font f) = 0;
};
