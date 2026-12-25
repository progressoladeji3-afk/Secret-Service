#include "Draw.h"
#include "../Utils/Log.h"

// Temporary stubs.
// Later these will call CLEO drawing opcodes or RenderWare functions
// so the menu is fully visible in-game without MenuVSL.

void Draw::DrawRect(float x, float y, float w, float h, int r, int g, int b, int a)
{
    // TODO: Implement with CLEO or RW
    // For skeleton we only log once in a while if needed
}

void Draw::DrawText(const std::string& text, float x, float y, int r, int g, int b)
{
    // TODO: Implement with CLEO DRAW_TEXT or similar
}
