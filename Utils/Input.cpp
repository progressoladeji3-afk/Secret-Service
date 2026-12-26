#include "Input.h"
#include "Log.h"

#include <mod/amlmod.h>
#include <dlfcn.h>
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
    GetMenuScale(sx, sy);
    x = m_TouchX / sx;
    y = m_TouchY / sy;
}
