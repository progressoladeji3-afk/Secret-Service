#include "Draw.h"
#include "../Utils/Log.h"

// Simple temporary implementation.
// For a real production menu we will later switch to CSprite2d::DrawRect
// and proper text drawing. For now this is enough to see the menu structure
// and confirm the logic works.

void Draw::DrawRect(float x, float y, float w, float h, int r, int g, int b, int a)
{
    // TODO: Real implementation with CSprite2d or CLEO drawing opcodes.
    // For the skeleton we just keep the call so the menu logic stays correct.
    // When we add real drawing, the menu will instantly become visible.
}

void Draw::DrawText(const std::string& text, float x, float y, int r, int g, int b)
{
    // Same as above – placeholder so the call sites compile and run.
    // Real text drawing will be added in the next drawing pass.
}
