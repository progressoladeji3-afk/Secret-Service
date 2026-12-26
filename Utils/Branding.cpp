#include "Branding.h"
#include "Log.h"
#include "Config.h"
#include "Input.h"
#include "../SecretServiceHQ.h"
#include "../Mod.h"
#include "../Menu/Menu.h"
#include "../Menu/CustomUI.h"

#include <mod/amlmod.h>
#include <string>
#include <cstdio>
#include <sys/stat.h>

#include "menuvsl/IMenuVSL.h"

struct RwTexture;

extern void* g_menuVSL;
extern bool* userPaused;
extern bool* codePaused;

static IMenuVSL* menuVSL = nullptr;
static CSprite2d g_LogoSprite;
static bool g_LogoTried = false;
static bool g_LogoOk = false;
static int g_LogoLoadDelayMs = 0;

static float g_LogoX = 40.0f;
static float g_LogoY = 160.0f;
static const float LOGO_W = 210.0f;
static const float LOGO_H = 76.0f;
static bool g_Dragging = false;
static float g_DragOffX = 0.0f;
static float g_DragOffY = 0.0f;
static float g_PressX = 0.0f;
static float g_PressY = 0.0f;
static bool g_PressOnLogo = false;
static bool g_LogoTapped = false;
static bool g_MovedBeyondTap = false;
static const float TAP_SLOP = 16.0f;

static const float LOGO_MIN = 2.0f;
static const float LOGO_MAX_X = 2400.0f;
static const float LOGO_MAX_Y = 1400.0f;

// Only show floating logo after the player has visited HQ (or closed a menu once)
static bool g_FloatingUnlocked = false;

bool Branding::HasMenuVSL()
{
    return menuVSL != nullptr;
}

void* Branding::GetMenuVSL()
{
    return menuVSL;
}

CSprite2d* Branding::GetLogoSprite()
{
    if (g_LogoOk && g_LogoSprite.m_pTexture)
        return &g_LogoSprite;
    return nullptr;
}

bool Branding::WasLogoTapped()
{
    if (!g_LogoTapped) return false;
    g_LogoTapped = false;
    return true;
}

void Branding::UnlockFloatingLogo()
{
    g_FloatingUnlocked = true;
}

bool Branding::IsFloatingUnlocked()
{
    return g_FloatingUnlocked;
}

static bool PointInLogo(float x, float y)
{
    return x >= g_LogoX && x <= g_LogoX + LOGO_W
        && y >= g_LogoY && y <= g_LogoY + LOGO_H;
}

static bool IsGamePaused()
{
    if (userPaused && *userPaused) return true;
    if (codePaused && *codePaused) return true;
    return false;
}

void Branding::TryLoadLogo()
{
    if (g_LogoTried || !menuVSL) return;
    g_LogoTried = true;
    g_LogoSprite.m_pTexture = nullptr;
    g_LogoOk = false;

    std::string path = SSConfig::GetConfigFolder() + "/assets/ss_logo.png";

    struct stat st;
    if (stat(path.c_str(), &st) != 0)
    {
        Log::Info("Branding: no ss_logo.png yet at: " + path);
        return;
    }
    if (st.st_size > 400 * 1024)
    {
        Log::Error("Branding: ss_logo.png too large — use under 300KB");
        return;
    }

    void* tex = nullptr;
    try { tex = menuVSL->LoadRwTextureFromFile(path, "ss_logo", false); }
    catch (...) { tex = nullptr; }

    if (tex)
    {
        g_LogoSprite.m_pTexture = reinterpret_cast<RwTexture*>(tex);
        g_LogoOk = true;
        Log::Info("Branding: loaded logo");
    }
}

void Branding::Init()
{
    menuVSL = reinterpret_cast<IMenuVSL*>(g_menuVSL);
    if (!menuVSL)
    {
        Log::Error("Branding: MenuVSL NOT found");
        return;
    }

    SSConfig::GetFloatingLogoPos(g_LogoX, g_LogoY);
    g_LogoLoadDelayMs = 2000;
    g_LogoTried = false;
    g_FloatingUnlocked = false;

    CustomUI::Init();

    menuVSL->AddOnRender([]() {
        // Invisible, off-screen rectangle used to measure the menu scale.
        menuVSL->SetDrawWithFixedScale(true);
        Input::BeginScaleProbe();
        menuVSL->DrawRect(CVector2D(5000, 5000), CVector2D(1000, 1000), CRGBA(0, 0, 0, 0));
        Input::EndScaleProbe(1000.0f, 1000.0f);

        Branding::DrawHQWorldLogo();
        CustomUI::Draw();
        Branding::DrawFloatingLogo();
        Branding::DrawProximityTick();
    });
}

void Branding::Update(int dt)
{
    if (!menuVSL) return;

    if (!g_LogoTried)
    {
        g_LogoLoadDelayMs -= dt;
        if (g_LogoLoadDelayMs <= 0)
            TryLoadLogo();
    }

    if (!Mod::m_HasCleoInitialized) return;
    if (IsGamePaused()) return;

    // Unlock floating logo the first time player is near HQ
    if (!g_FloatingUnlocked && SecretServiceHQ::m_PlayerNearHQ)
        g_FloatingUnlocked = true;

    if (Menu::m_Visible)
    {
        g_Dragging = false;
        g_PressOnLogo = false;
        return;
    }

    if (!g_FloatingUnlocked) return;

    float tx, ty;
    Input::GetTouchMenu(tx, ty);
    bool down = Input::IsTouchDown();

    if (down && !g_PressOnLogo && PointInLogo(tx, ty))
    {
        g_PressOnLogo = true;
        g_Dragging = false;
        g_MovedBeyondTap = false;
        g_PressX = tx;
        g_PressY = ty;
        g_DragOffX = tx - g_LogoX;
        g_DragOffY = ty - g_LogoY;
    }

    if (down && g_PressOnLogo)
    {
        float dx = tx - g_PressX;
        float dy = ty - g_PressY;
        if (dx * dx + dy * dy > TAP_SLOP * TAP_SLOP)
        {
            g_MovedBeyondTap = true;
            g_Dragging = true;
        }
        if (g_Dragging)
        {
            g_LogoX = tx - g_DragOffX;
            g_LogoY = ty - g_DragOffY;
            if (g_LogoX < LOGO_MIN) g_LogoX = LOGO_MIN;
            if (g_LogoY < LOGO_MIN) g_LogoY = LOGO_MIN;
            if (g_LogoX > LOGO_MAX_X) g_LogoX = LOGO_MAX_X;
            if (g_LogoY > LOGO_MAX_Y) g_LogoY = LOGO_MAX_Y;
        }
    }

    if (!down && g_PressOnLogo)
    {
        if (!g_MovedBeyondTap)
            g_LogoTapped = true;
        else
            SSConfig::SetFloatingLogoPos(g_LogoX, g_LogoY);

        g_PressOnLogo = false;
        g_Dragging = false;
    }
}

void Branding::DrawHQWorldLogo()
{
    if (!menuVSL || !Mod::m_HasCleoInitialized) return;
    if (Menu::m_Visible) return;
    if (IsGamePaused()) return;

    CVector pos(
        SecretServiceHQ::m_HQPosition.x,
        SecretServiceHQ::m_HQPosition.y,
        SecretServiceHQ::m_HQPosition.z + 1.2f
    );

    menuVSL->SetDrawWithFixedScale(false);
    menuVSL->DrawWorldText("~y~SECRET SERVICE", pos, CRGBA(255, 215, 0, 255), ALIGN_CENTER);
    CVector pos2 = pos;
    pos2.z -= 0.35f;
    menuVSL->DrawWorldText("~w~HQ", pos2, CRGBA(255, 255, 255, 255), ALIGN_CENTER);
    menuVSL->SetDrawWithFixedScale(true);
}

void Branding::DrawFloatingLogo()
{
    if (!menuVSL || !Mod::m_HasCleoInitialized) return;
    if (Menu::m_Visible) return;
    if (!g_FloatingUnlocked) return;
    if (IsGamePaused()) return;

    menuVSL->SetDrawWithFixedScale(true);

    // Navy and gold badge button
    const CRGBA gold(255, 200, 40, 255);
    const CRGBA navy(12, 28, 72, 240);
    menuVSL->DrawRect(CVector2D(g_LogoX - 3, g_LogoY - 3), CVector2D(LOGO_W + 6, LOGO_H + 6), gold);
    menuVSL->DrawRect(CVector2D(g_LogoX, g_LogoY), CVector2D(LOGO_W, LOGO_H), navy);
    menuVSL->DrawRect(CVector2D(g_LogoX + 4, g_LogoY + 4), CVector2D(LOGO_W - 8, 1.5f), gold);
    menuVSL->DrawRect(CVector2D(g_LogoX + 4, g_LogoY + LOGO_H - 5.5f), CVector2D(LOGO_W - 8, 1.5f), gold);

    if (g_LogoOk && g_LogoSprite.m_pTexture)
    {
        menuVSL->DrawSprite(&g_LogoSprite, CVector2D(g_LogoX + 7, g_LogoY + 8), CVector2D(60, 60));
    }
    else
    {
        menuVSL->DrawRect(CVector2D(g_LogoX + 17, g_LogoY + 18), CVector2D(40, 40), gold);
        menuVSL->DrawString("SS", CVector2D(g_LogoX + 37, g_LogoY + 27), navy, ALIGN_CENTER);
    }

    menuVSL->DrawString("~w~SECRET", CVector2D(g_LogoX + 137, g_LogoY + 14), CRGBA(255, 255, 255, 255), ALIGN_CENTER);
    menuVSL->DrawString("~w~SERVICE", CVector2D(g_LogoX + 137, g_LogoY + 40), CRGBA(255, 255, 255, 255), ALIGN_CENTER);
}

// Danilo-style proximity tick when near FBI Rancher or HQ (before floating unlocked)
static bool g_NearFBI = false;
static float g_TickX = 560.0f;
static float g_TickY = 200.0f;
static const float TICK_SIZE = 64.0f;
static bool g_TickPress = false;
static float g_TickPressX = 0, g_TickPressY = 0;

void Branding::SetNearFBI(bool near)
{
    g_NearFBI = near;
}

void Branding::DrawProximityTick()
{
    if (!menuVSL || !Mod::m_HasCleoInitialized) return;
    if (Menu::m_Visible || IsGamePaused() || (!g_NearFBI && !SecretServiceHQ::m_PlayerNearHQ))
    {
        g_TickPress = false; // forget a half-finished tap
        return;
    }

    // Only show the tick when the floating logo is not yet unlocked OR when near FBI car
    if (!g_NearFBI && g_FloatingUnlocked) return;

    menuVSL->SetDrawWithFixedScale(true);

    float x = g_TickX;
    float y = g_TickY;

    // Green checkmark button (Danilo style)
    menuVSL->DrawRect(CVector2D(x - 3, y - 3), CVector2D(TICK_SIZE + 6, TICK_SIZE + 6), CRGBA(0, 0, 0, 160));
    menuVSL->DrawRect(CVector2D(x, y), CVector2D(TICK_SIZE, TICK_SIZE), CRGBA(20, 140, 60, 230));
    // Tick mark drawn from small squares (the game font has no tick symbol)
    const CRGBA white(255, 255, 255, 255);
    for (int i = 0; i <= 8; ++i)
        menuVSL->DrawRect(CVector2D(x + 12 + i * 1.8f, y + 30 + i * 1.8f), CVector2D(8, 8), white);
    for (int i = 0; i <= 16; ++i)
        menuVSL->DrawRect(CVector2D(x + 27 + i * 1.6f, y + 44 - i * 1.8f), CVector2D(8, 8), white);

    // Touch handling for the tick
    float tx, ty;
    Input::GetTouchMenu(tx, ty);
    bool down = Input::IsTouchDown();

    bool inTick = (tx >= x && tx <= x + TICK_SIZE && ty >= y && ty <= y + TICK_SIZE);

    if (down && !g_TickPress && inTick)
    {
        g_TickPress = true;
        g_TickPressX = tx;
        g_TickPressY = ty;
    }
    if (!down && g_TickPress)
    {
        float dx = tx - g_TickPressX;
        float dy = ty - g_TickPressY;
        if (dx * dx + dy * dy < 25 * 25 && inTick)
        {
            g_FloatingUnlocked = true;
            if (Mod::m_IsAgent)
                Menu::OpenMain();
            else
                Menu::OpenRecruitment();
        }
        g_TickPress = false;
    }
}
