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

static IMenuVSL* menuVSL = nullptr;
static CSprite2d g_LogoSprite;
static bool g_LogoTried = false;
static bool g_LogoOk = false;
static int g_LogoLoadDelayMs = 0;

static float g_LogoX = 40.0f;
static float g_LogoY = 160.0f;
static const float LOGO_SIZE = 72.0f;
static bool g_Dragging = false;
static float g_DragOffX = 0.0f;
static float g_DragOffY = 0.0f;
static float g_PressX = 0.0f;
static float g_PressY = 0.0f;
static bool g_PressOnLogo = false;
static bool g_LogoTapped = false;
static bool g_MovedBeyondTap = false;
static const float TAP_SLOP = 18.0f;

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

static bool PointInLogo(float x, float y)
{
    return x >= g_LogoX && x <= g_LogoX + LOGO_SIZE
        && y >= g_LogoY && y <= g_LogoY + LOGO_SIZE;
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
        Log::Info("Branding: no ss_logo.png yet. Place a SMALL PNG (max ~256x256, under 300KB) at: " + path);
        return;
    }
    if (st.st_size > 400 * 1024)
    {
        Log::Error("Branding: ss_logo.png is too large (" + std::to_string((int)st.st_size) +
                   " bytes). Use max 256x256 PNG under 300KB to avoid black screen.");
        return;
    }

    void* tex = nullptr;
    try { tex = menuVSL->LoadRwTextureFromFile(path, "ss_logo", false); }
    catch (...) { tex = nullptr; }

    if (tex)
    {
        g_LogoSprite.m_pTexture = reinterpret_cast<RwTexture*>(tex);
        g_LogoOk = true;
        Log::Info("Branding: loaded logo " + path);
    }
    else
        Log::Info("Branding: logo load failed — gold badge fallback");
}

void Branding::Init()
{
    menuVSL = reinterpret_cast<IMenuVSL*>(g_menuVSL);
    if (!menuVSL)
    {
        Log::Error("Branding: MenuVSL NOT found — install libMenuVSL.so");
        return;
    }

    Log::Info("Branding: MenuVSL bound — CustomUI + floating logo");

    SSConfig::GetFloatingLogoPos(g_LogoX, g_LogoY);
    g_LogoLoadDelayMs = 2000;
    g_LogoTried = false;

    CustomUI::Init();

    menuVSL->AddOnRender([]() {
        Branding::DrawHQWorldLogo();
        CustomUI::Draw();           // full mockup panels when menu open
        Branding::DrawFloatingLogo(); // keep logo above when menu closed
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

    // Custom menu owns touch while open
    if (Menu::m_Visible)
    {
        g_Dragging = false;
        g_PressOnLogo = false;
        return;
    }

    float tx = Input::GetTouchX();
    float ty = Input::GetTouchY();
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
            if (g_LogoX < 4.0f) g_LogoX = 4.0f;
            if (g_LogoY < 4.0f) g_LogoY = 4.0f;
            if (g_LogoX > 900.0f) g_LogoX = 900.0f;
            if (g_LogoY > 500.0f) g_LogoY = 500.0f;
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
    if (Menu::m_Visible) return; // hide world text while menu open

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
    if (Menu::m_Visible) return; // hide floating button while full menu open

    menuVSL->SetDrawWithFixedScale(true);

    menuVSL->DrawRect(
        CVector2D(g_LogoX - 4.0f, g_LogoY - 4.0f),
        CVector2D(LOGO_SIZE + 8.0f, LOGO_SIZE + 8.0f),
        CRGBA(0, 0, 0, 140)
    );
    menuVSL->DrawRect(
        CVector2D(g_LogoX, g_LogoY),
        CVector2D(LOGO_SIZE, LOGO_SIZE),
        CRGBA(12, 28, 72, 230)
    );

    if (g_LogoOk && g_LogoSprite.m_pTexture)
    {
        menuVSL->DrawSprite(
            &g_LogoSprite,
            CVector2D(g_LogoX + 6.0f, g_LogoY + 6.0f),
            CVector2D(LOGO_SIZE - 12.0f, LOGO_SIZE - 12.0f)
        );
    }
    else
    {
        menuVSL->DrawRect(
            CVector2D(g_LogoX + 14.0f, g_LogoY + 14.0f),
            CVector2D(LOGO_SIZE - 28.0f, LOGO_SIZE - 28.0f),
            CRGBA(255, 200, 40, 255)
        );
        menuVSL->DrawString(
            "~y~SS",
            CVector2D(g_LogoX + LOGO_SIZE * 0.5f, g_LogoY + LOGO_SIZE * 0.38f),
            CRGBA(12, 28, 72, 255),
            ALIGN_CENTER
        );
    }
}
