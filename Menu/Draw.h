#pragma once

#include <string>

// Built-in drawing helpers (no MenuVSL)
// These will later be backed by CLEO drawing opcodes or direct RW calls.

class Draw
{
public:
    static void DrawRect(float x, float y, float w, float h, int r, int g, int b, int a);
    static void DrawText(const std::string& text, float x, float y, int r, int g, int b);
};
