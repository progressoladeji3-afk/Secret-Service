#include "Draw.h"
#include "../Utils/Log.h"

#include <mod/amlmod.h>
#include <dlfcn.h>
#include <cstring>

// Minimal structs matching GTA SA Android
struct CRect
{
    float left, top, right, bottom;
    CRect() : left(0), top(0), right(0), bottom(0) {}
    CRect(float l, float t, float r, float b) : left(l), top(t), right(r), bottom(b) {}
};

struct CRGBA_Game
{
    unsigned char r, g, b, a;
    CRGBA_Game() : r(0), g(0), b(0), a(255) {}
    CRGBA_Game(unsigned char R, unsigned char G, unsigned char B, unsigned char A = 255)
        : r(R), g(G), b(B), a(A) {}
};

// Match MenuVSL signatures closely
static void (*CSprite2d_DrawRect)(CRect const& posn, CRGBA_Game const& color) = nullptr;

// Font path disabled for now — CFont::SetColor SIGSEGV on this build (see crash log).
// All player-facing text goes through CLEO GXT (SHOW_TEXT_BOX) until we re-enable safely.
static bool g_RectsReady = false;
static bool g_FontEnabled = false; // keep false until SetColor is verified

void Draw::Init()
{
    void* hGTASA = dlopen("libGTASA.so", RTLD_LAZY);
    if (!hGTASA)
    {
        Log::Error("Draw::Init — dlopen libGTASA.so failed");
        return;
    }

    SET_TO(CSprite2d_DrawRect, aml->GetSym(hGTASA, "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA"));

    g_RectsReady = (CSprite2d_DrawRect != nullptr);
    g_FontEnabled = false; // intentional: avoid CFont::SetColor crash

    if (g_RectsReady)
        Log::Info("Draw::Init — CSprite2d rects ready; CFont text DISABLED (crash workaround)");
    else
        Log::Error("Draw::Init — CSprite2d_DrawRect missing");
}

bool Draw::IsReady()
{
    return g_RectsReady;
}

void Draw::DrawRect(float x, float y, float w, float h, int r, int g, int b, int a)
{
    if (!CSprite2d_DrawRect) return;
    CRect rect(x, y, x + w, y + h);
    CRGBA_Game col((unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a);
    CSprite2d_DrawRect(rect, col);
}

void Draw::DrawText(const std::string& text, float x, float y, int r, int g, int b)
{
    // Disabled — caused SIGSEGV in CFont::SetColor when entering HQ marker.
    // Use CLEO FXT / SHOW_TEXT_BOX for all messages instead.
    (void)text; (void)x; (void)y; (void)r; (void)g; (void)b;
}

void Draw::DrawTextGxt(const std::string& text, float x, float y, SS_CRGBA color, float scale)
{
    (void)text; (void)x; (void)y; (void)color; (void)scale;
}
