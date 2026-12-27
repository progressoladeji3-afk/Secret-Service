#include "Input.h"
#include "Log.h"

#include <mod/amlmod.h>
#include <dlfcn.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

// Declared in main.cpp (same pattern as Danilo MenuVSL)
struct CVector2D { float x, y; };
extern CVector2D *m_vecCachedPos;
extern bool *CTouchInterface_m_bTouchDown;

bool Input::m_TouchDown = false;
bool Input::m_PrevTouchDown = false;
bool Input::m_TouchReleased = false;
float Input::m_TouchX = 0.0f;
float Input::m_TouchY = 0.0f;

void Input::Update(int dt)
{
    m_TouchReleased = false;

    // Position from game touch cache
    if (m_vecCachedPos)
    {
        m_TouchX = m_vecCachedPos->x;
        m_TouchY = m_vecCachedPos->y;
    }

    // Pressed state from game (Danilo style)
    bool down = false;
    if (CTouchInterface_m_bTouchDown)
        down = *CTouchInterface_m_bTouchDown;
    else
        down = m_TouchDown; // fallback if only CLEO SS_SEND_TOUCH is used

    if (m_PrevTouchDown && !down)
        m_TouchReleased = true;

    m_TouchDown = down;
    m_PrevTouchDown = down;
}

void Input::SetTouchState(int touchId, bool down)
{
    // CLEO opcode path (optional)
    if (touchId == 0 || touchId == 1)
        m_TouchDown = down;
}

bool Input::WasTouchJustReleased()
{
    return m_TouchReleased;
}

bool Input::IsTouchDown()
{
    return m_TouchDown;
}

float Input::GetTouchX()
{
    return m_TouchX;
}

float Input::GetTouchY()
{
    return m_TouchY;
}

extern void* g_menuVSL;
extern int (*ScreenGetWidth)();
extern int (*ScreenGetHeight)();

static float s_MeasuredX = 0.0f, s_MeasuredY = 0.0f;
static bool s_Probing = false;
static float s_ProbeW = 0.0f, s_ProbeH = 0.0f;

// GTA's CSprite2d::DrawRect. MenuVSL sends every rectangle through it, already
// converted to screen pixels (left, top, right, bottom).
static void (*s_DrawRectOrig)(const float* rect, const void* color) = nullptr;
static void DrawRectHook(const float* rect, const void* color)
{
    if (s_Probing && rect)
    {
        s_ProbeW = fabsf(rect[2] - rect[0]);
        s_ProbeH = fabsf(rect[3] - rect[1]);
    }
    s_DrawRectOrig(rect, color);
}

void Input::InstallScaleProbe(void* drawRectAddr)
{
    if (!drawRectAddr) { Log::Error("Scale probe: DrawRect not found"); return; }
    aml->Hook(drawRectAddr, (void*)&DrawRectHook, (void**)&s_DrawRectOrig);
}

void Input::BeginScaleProbe()
{
    s_ProbeW = s_ProbeH = 0.0f;
    s_Probing = true;
}

void Input::EndScaleProbe(float unitsW, float unitsH)
{
    s_Probing = false;
    if (s_ProbeW <= 0.0f || s_ProbeH <= 0.0f) return;
    float x = s_ProbeW / unitsW, y = s_ProbeH / unitsH;
    if (s_MeasuredX <= 0.0f)
        Log::Info("Measured menu scale: " + std::to_string(x) + " x " + std::to_string(y));
    s_MeasuredX = x;
    s_MeasuredY = y;
}

// Reads a number such as "menu_screen_width" : 1080.0 from MenuVSL's settings.
static float ReadMenuSetting(const std::string& json, const char* key, float fallback)
{
    size_t at = json.find(std::string("\"") + key + "\"");
    if (at == std::string::npos) return fallback;
    at = json.find(':', at);
    if (at == std::string::npos) return fallback;
    float value = (float)atof(json.c_str() + at + 1);
    return value > 1.0f ? value : fallback;
}

// Screen pixels per menu unit, exactly as MenuVSL draws.
static void GetMenuScale(float& sx, float& sy)
{
    static float s_X = 0.0f, s_Y = 0.0f;
    if (s_X > 0.0f) { sx = s_X; sy = s_Y; return; }
    sx = sy = 1.0f;
    if (!g_menuVSL) return;

    // Preferred: ask MenuVSL's own FixPositionX / FixPositionY.
    typedef float (*FixFn)(float);
    Dl_info info;
    void** vtable = *reinterpret_cast<void***>(g_menuVSL);
    if (dladdr(vtable[0], &info) && info.dli_fname)
    {
        if (void* lib = dlopen(info.dli_fname, RTLD_LAZY))
        {
            FixFn fx = (FixFn)dlsym(lib, "_ZN7MenuVSL12FixPositionXEf");
            FixFn fy = (FixFn)dlsym(lib, "_ZN7MenuVSL12FixPositionYEf");
            if (fx && fy)
            {
                float x = fx(1000.0f) / 1000.0f, y = fy(1000.0f) / 1000.0f;
                if (x > 0.0f && y > 0.0f)
                {
                    s_X = sx = x; s_Y = sy = y;
                    Log::Info("Touch scale from MenuVSL: " + std::to_string(x) + " x " + std::to_string(y));
                }
                return; // zero means MenuVSL is not ready yet; try again
            }
        }
    }

    // Fallback: MenuVSL's settings file, else its default 1080x580.
    int sw = ScreenGetWidth ? ScreenGetWidth() : 0;
    int sh = ScreenGetHeight ? ScreenGetHeight() : 0;
    if (sw <= 0 || sh <= 0) return;

    std::string json;
    std::string path = std::string(aml->GetConfigPath()) + "/menuVSL/data.json";
    if (FILE* f = fopen(path.c_str(), "rb"))
    {
        char buf[512];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), f)) > 0) json.append(buf, n);
        fclose(f);
    }
    s_X = sx = (float)sw / ReadMenuSetting(json, "menu_screen_width", 1080.0f);
    s_Y = sy = (float)sh / ReadMenuSetting(json, "menu_screen_height", 580.0f);
    Log::Info("Touch scale from settings: " + std::to_string(sx) + " x " + std::to_string(sy));
}

void Input::GetTouchMenu(float& x, float& y)
{
    float sx, sy;
    bool measured;
    GetScaleInfo(sx, sy, measured);
    x = m_TouchX / sx;
    y = m_TouchY / sy;
}

void Input::GetScaleInfo(float& sx, float& sy, bool& measured)
{
    measured = s_MeasuredX > 0.0f;
    if (measured) { sx = s_MeasuredX; sy = s_MeasuredY; }
    else GetMenuScale(sx, sy);
}

static bool s_BlockGameTouch = false;

static bool (*s_LookTouchedOrig)(void* self, CVector2D* out) = nullptr;
static bool LookTouchedHook(void* self, CVector2D* out)
{
    if (!s_BlockGameTouch) return s_LookTouchedOrig(self, out);
    if (out) out->x = out->y = 0.0f;
    return false;
}

static bool (*s_LookHeldOrig)(void* self) = nullptr;
static bool LookHeldHook(void* self)
{
    return !s_BlockGameTouch && s_LookHeldOrig(self);
}

static bool (*s_MoveTouchedOrig)(void* self, CVector2D* out) = nullptr;
static bool MoveTouchedHook(void* self, CVector2D* out)
{
    if (!s_BlockGameTouch) return s_MoveTouchedOrig(self, out);
    if (out) out->x = out->y = 0.0f;
    return false;
}

void Input::InstallGameTouchBlock(void* lookTouched, void* lookHeld, void* moveTouched)
{
    if (lookTouched) aml->Hook(lookTouched, (void*)&LookTouchedHook, (void**)&s_LookTouchedOrig);
    else Log::Error("Camera block: look region not found");
    if (lookHeld) aml->Hook(lookHeld, (void*)&LookHeldHook, (void**)&s_LookHeldOrig);
    if (moveTouched) aml->Hook(moveTouched, (void*)&MoveTouchedHook, (void**)&s_MoveTouchedOrig);
    else Log::Error("Camera block: move region not found");
    Log::Info("Camera block installed");
}

void Input::SetGameTouchBlocked(bool blocked)
{
    s_BlockGameTouch = blocked;
}
