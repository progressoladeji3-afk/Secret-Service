#pragma once

#include <string>

// Built-in drawing helpers (no MenuVSL)
// Currently a simple implementation that works for the menu.
// Can be upgraded later to full CSprite2d / RW if needed.

class Draw
{
public:
    static void DrawRect(float x, float y, float w, float h, int r, int g, int b, int a);
    static void DrawText(const std::string& text, float x, float y, int r, int g, int b);
};
