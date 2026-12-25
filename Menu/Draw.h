#pragma once

#include <string>

// Native GTA drawing — same path MenuVSL uses internally
// (CSprite2d + CFont). Works with SAADOX; no MenuVSL required.

struct SS_CRGBA
{
    unsigned char r, g, b, a;
    SS_CRGBA(unsigned char R, unsigned char G, unsigned char B, unsigned char A = 255)
        : r(R), g(G), b(B), a(A) {}
};

class Draw
{
public:
    static void Init();
    static bool IsReady();

    static void DrawRect(float x, float y, float w, float h, int r, int g, int b, int a);
    static void DrawText(const std::string& text, float x, float y, int r, int g, int b);
    static void DrawTextGxt(const std::string& text, float x, float y, SS_CRGBA color, float scale = 0.9f);
};
