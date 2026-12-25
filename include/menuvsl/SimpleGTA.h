#pragma once

// Minimal types matching Danilo1301 MenuVSL (SimpleGTA.h)

#ifndef __SS_CVECTOR_DEFINED__
#define __SS_CVECTOR_DEFINED__
class CVector {
public:
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    CVector() = default;
    CVector(float x, float y, float z) : x(x), y(y), z(z) {}
};
#endif

class CVector2D {
public:
    float x = 0.0f;
    float y = 0.0f;
    CVector2D(float x = 0.0f, float y = 0.0f) : x(x), y(y) {}
};

class CRGBA {
public:
    unsigned char r = 0, g = 0, b = 0, a = 255;
    CRGBA(unsigned char r, unsigned char g, unsigned char b) : r(r), g(g), b(b), a(255) {}
    CRGBA(unsigned char r, unsigned char g, unsigned char b, unsigned char a) : r(r), g(g), b(b), a(a) {}
};

class CRect {
public:
    float left = 0, top = 0, right = 0, bottom = 0;
    CRect(float l, float t, float r, float b) : left(l), top(t), right(r), bottom(b) {}
};

class CSprite2d {
public:
    struct RwTexture* m_pTexture = nullptr;
};

enum eFontAlignment : unsigned char {
    ALIGN_CENTER,
    ALIGN_LEFT,
    ALIGN_RIGHT
};

enum eFontStyle : unsigned char {
    FONT_GOTHIC,
    FONT_SUBTITLES,
    FONT_MENU,
    FONT_PRICEDOWN
};
