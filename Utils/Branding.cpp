#include "Branding.h"
#include "Log.h"
#include "Config.h"
#include "../SecretServiceHQ.h"
#include "../Mod.h"

#include <mod/amlmod.h>
#include <string>

#include "menuvsl/IMenuVSL.h"

// Set from main.cpp via GetInterface("MenuVSL")
extern void* g_menuVSL;

static IMenuVSL* menuVSL = nullptr;
static CSprite2d g_LogoSprite;
static bool g_LogoTried = false;

bool Branding::HasMenuVSL()
{
    return menuVSL != nullptr;
}

void* Branding::GetMenuVSL()
{
    return menuVSL;
}

void Branding::Init()
{
    menuVSL = reinterpret_cast<IMenuVSL*>(g_menuVSL);
    if (!menuVSL)
    {
        Log::Error("Branding: MenuVSL NOT found — install libMenuVSL.so for elegant menu + logo");
        return;
    }

    Log::Info("Branding: MenuVSL bound — logo + windows + world text enabled");

    if (!g_LogoTried)
    {
        g_LogoTried = true;
        g_LogoSprite.m_pTexture = nullptr;
        std::string path = SSConfig::GetConfigFolder() + "/assets/ss_logo.png";
        void* tex = menuVSL->LoadRwTextureFromFile(path, "ss_logo", true);
        if (tex)
        {
            g_LogoSprite.m_pTexture = reinterpret_cast<RwTexture*>(tex);
            Log::Info("Branding: loaded logo " + path);
        }
        else
        {
            Log::Info("Branding: no ss_logo.png yet. Place at: " + path);
        }
    }

    menuVSL->AddOnRender([]() {
        Branding::DrawHQWorldLogo();
        Branding::DrawStatusBar();
    });
}

void Branding::DrawHQWorldLogo()
{
    if (!menuVSL) return;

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

void Branding::DrawStatusBar()
{
    if (!menuVSL) return;

    // Only show status when agent or near HQ
    if (!Mod::m_IsAgent && !SecretServiceHQ::m_PlayerNearHQ)
        return;

    menuVSL->SetDrawWithFixedScale(true);

    const float barX = 40.0f;
    const float barY = 20.0f;
    const float barW = 340.0f;
    const float barH = 58.0f;

    menuVSL->DrawRect(CVector2D(barX, barY), CVector2D(barW, barH), CRGBA(10, 15, 30, 220));

    if (g_LogoSprite.m_pTexture)
    {
        menuVSL->DrawSprite(&g_LogoSprite, CVector2D(barX + 8.0f, barY + 6.0f), CVector2D(46.0f, 46.0f));
        menuVSL->DrawString("~y~SECRET SERVICE", CVector2D(barX + 62.0f, barY + 12.0f), CRGBA(255, 215, 0, 255), ALIGN_LEFT);
    }
    else
    {
        menuVSL->DrawString("~y~[*] SECRET SERVICE", CVector2D(barX + 16.0f, barY + 12.0f), CRGBA(255, 215, 0, 255), ALIGN_LEFT);
    }

    std::string status = Mod::m_IsAgent
        ? (Mod::m_Enabled ? "~g~ON DUTY" : "~w~OFF DUTY")
        : "~r~RECRUITMENT";
    menuVSL->DrawString(status, CVector2D(barX + 16.0f, barY + 34.0f), CRGBA(255, 255, 255, 255), ALIGN_LEFT);
}
