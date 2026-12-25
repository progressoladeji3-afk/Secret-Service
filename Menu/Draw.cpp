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
    CRGBA_Game(unsigned char R, unsigned char G, unsigned char B, unsigned char A = 255)
        : r(R), g(G), b(B), a(A) {}
};

static void (*CSprite2d_DrawRect)(CRect const& posn, CRGBA_Game const& color) = nullptr;
static void (*CFont_PrintString)(float x, float y, unsigned short* text) = nullptr;
static void (*CFont_SetOrientation)(unsigned char align) = nullptr;
static void (*CFont_SetScale)(float scale) = nullptr; // Android SA: single float
static void (*CFont_SetFontStyle)(short style) = nullptr;
static void (*CFont_SetWrapx)(float value) = nullptr;
static void (*CFont_SetProportional)(bool on) = nullptr;
static void (*CFont_SetColor)(CRGBA_Game color) = nullptr;
static void (*CFont_SetDropShadowPosition)(char value) = nullptr;
static void (*AsciiToGxtChar)(const char* txt, unsigned short* ret) = nullptr;
static void (*RenderFontBuffer)(void) = nullptr;

static bool g_DrawReady = false;
static unsigned short g_GxtBuf[256];

void Draw::Init()
{
    void* hGTASA = dlopen("libGTASA.so", RTLD_LAZY);
    if (!hGTASA)
    {
        Log::Error("Draw::Init — dlopen libGTASA.so failed");
        return;
    }

    SET_TO(CSprite2d_DrawRect, aml->GetSym(hGTASA, "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA"));
    SET_TO(CFont_PrintString, aml->GetSym(hGTASA, "_ZN5CFont11PrintStringEffPt"));
    SET_TO(CFont_SetOrientation, aml->GetSym(hGTASA, "_ZN5CFont14SetOrientationEh"));
    SET_TO(CFont_SetScale, aml->GetSym(hGTASA, "_ZN5CFont8SetScaleEf"));
    SET_TO(CFont_SetFontStyle, aml->GetSym(hGTASA, "_ZN5CFont12SetFontStyleEh"));
    SET_TO(CFont_SetWrapx, aml->GetSym(hGTASA, "_ZN5CFont8SetWrapxEf"));
    SET_TO(CFont_SetProportional, aml->GetSym(hGTASA, "_ZN5CFont15SetProportionalEh"));
    SET_TO(CFont_SetColor, aml->GetSym(hGTASA, "_ZN5CFont8SetColorE5CRGBA"));
    SET_TO(CFont_SetDropShadowPosition, aml->GetSym(hGTASA, "_ZN5CFont21SetDropShadowPositionEa"));
    SET_TO(AsciiToGxtChar, aml->GetSym(hGTASA, "_Z14AsciiToGxtCharPKcPt"));
    SET_TO(RenderFontBuffer, aml->GetSym(hGTASA, "_ZN5CFont16RenderFontBufferEv"));

    g_DrawReady = (CSprite2d_DrawRect && CFont_PrintString && AsciiToGxtChar && RenderFontBuffer);

    if (g_DrawReady)
        Log::Info("Draw::Init — native CSprite2d/CFont ready (no MenuVSL needed)");
    else
        Log::Error("Draw::Init — some symbols missing; menu may not draw");
}

bool Draw::IsReady()
{
    return g_DrawReady;
}

void Draw::DrawRect(float x, float y, float w, float h, int r, int g, int b, int a)
{
    if (!CSprite2d_DrawRect) return;
    CRect rect(x, y, x + w, y + h);
    CSprite2d_DrawRect(rect, CRGBA_Game((unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a));
}

void Draw::DrawText(const std::string& text, float x, float y, int r, int g, int b)
{
    DrawTextGxt(text, x, y, SS_CRGBA((unsigned char)r, (unsigned char)g, (unsigned char)b, 255), 0.85f);
}

void Draw::DrawTextGxt(const std::string& text, float x, float y, SS_CRGBA color, float scale)
{
    if (!CFont_PrintString || !AsciiToGxtChar) return;

    memset(g_GxtBuf, 0, sizeof(g_GxtBuf));
    AsciiToGxtChar(text.c_str(), g_GxtBuf);

    if (CFont_SetScale) CFont_SetScale(scale);
    if (CFont_SetFontStyle) CFont_SetFontStyle(1); // bank gothic-ish
    if (CFont_SetProportional) CFont_SetProportional(true);
    if (CFont_SetOrientation) CFont_SetOrientation(1); // left
    if (CFont_SetWrapx) CFont_SetWrapx(x + 600.0f);
    if (CFont_SetDropShadowPosition) CFont_SetDropShadowPosition(1);
    if (CFont_SetColor) CFont_SetColor(CRGBA_Game(color.r, color.g, color.b, color.a));

    CFont_PrintString(x, y, g_GxtBuf);
    if (RenderFontBuffer) RenderFontBuffer();
}
