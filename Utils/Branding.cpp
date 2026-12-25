#include "Branding.h"
#include "Log.h"
#include "Config.h"
#include "../SecretServiceHQ.h"
#include "../Menu/Menu.h"
#include "../Mod.h"

#include <mod/amlmod.h>
#include <string>

// Forward-declared real interface pointer from main.cpp
struct IMenuVSL_Real;
extern void* g_menuVSL; // opaque; set in main.cpp

// We call MenuVSL through a small C-style thunk table we fill after GetInterface,
// to avoid fragile partial vtables. See Branding_BindMenuVSL().

typedef void (*Fn_DrawWorldText)(void* self, std::string text, float x, float y, float z, unsigned char r, unsigned char g, unsigned char b, unsigned char a, int align);
typedef void (*Fn_DrawString)(void* self, std::string text, float x, float y, unsigned char r, unsigned char g, unsigned char b, unsigned char a, int align);
typedef void (*Fn_DrawRect)(void* self, float x, float y, float w, float h, unsigned char r, unsigned char g, unsigned char b, unsigned char a);
typedef void (*Fn_SetFixedScale)(void* self, bool enabled);
typedef void* (*Fn_LoadTex)(void* self, std::string file, std::string name, bool flip);
typedef void (*Fn_DrawSprite)(void* self, void* sprite, float x, float y, float w, float h);
typedef void (*Fn_AddOnRender)(void* self, void (*fn)());

// Use the real IMenuVSL from a complete header-compatible approach:
// Include only what we need by casting to the methods via a local abstract class matching order.

namespace {

struct CVector { float x, y, z; CVector(float a, float b, float c):x(a),y(b),z(c){} };
struct CVector2D { float x, y; CVector2D(float a, float b):x(a),y(b){} };
struct CRGBA { unsigned char r,g,b,a; CRGBA(unsigned char R,unsigned char G,unsigned char B,unsigned char A=255):r(R),g(G),b(B),a(A){} };
enum eFontAlignment : unsigned char { ALIGN_CENTER=0, ALIGN_LEFT=1, ALIGN_RIGHT=2 };
struct CSprite2d { void* m_pTexture; };

// Full virtual layout matching Danilo IMenuVSL up through AddModCredits-ish — only call methods we need.
class IMenuVSL {
public:
    void* debug;
    unsigned int deltaTime;
    virtual void* AddWindow() = 0;
    virtual void* GetWindowsPlaceholder() = 0;
    virtual void DrawRect_CRect() = 0; // unused
    virtual void DrawRect(CVector2D position, CVector2D size, CRGBA color) = 0;
    virtual void DrawString(std::string text, CVector2D position, CRGBA color, eFontAlignment align) = 0;
    virtual void DrawRectWithString(std::string text, CVector2D pos, CVector2D boxSize, CRGBA boxColor, CRGBA textColor, eFontAlignment align) = 0;
    virtual void DrawSprite(CSprite2d* sprite, CVector2D pos, CVector2D size) = 0;
    virtual void* LoadRwTextureFromFile(std::string file, std::string textureName, bool flipHorizontal = false) = 0;
    virtual void* _unused1() = 0;
    virtual void* _unused2() = 0;
    virtual void* _unused3() = 0;
    virtual void SetGlobalIntVariable(std::string key, int value) = 0;
    virtual int GetGlobalIntVariable(std::string key) = 0;
    virtual CVector2D ConvertWorldPositionToScreenPosition(CVector worldPosition) = 0;
    virtual void DrawWorldText(std::string text, CVector position, CRGBA color, eFontAlignment align) = 0;
    virtual void AddOnRender(std::function<void()> fn) = 0;
    virtual void SetFontScale(float sx, float sy) = 0;
    virtual CVector2D GetFontScale() = 0;
    virtual void ResetFontScale() = 0;
    // 1.3+
    virtual void AddOnVehicleRenderBefore(std::function<void(void*)> fn) = 0;
    virtual void AddOnVehicleRenderAfter(std::function<void(void*)> fn) = 0;
    virtual void AddOnUpdate(std::function<void()> fn) = 0;
    virtual void AddOnProcessScripts(std::function<void()> fn) = 0;
    virtual void* GetVehicles() = 0;
    virtual void DrawRectWithStringMultiline(std::string, CVector2D, float, CVector2D, CRGBA, CRGBA, eFontAlignment) = 0;
    virtual void ShowPopup(std::string, std::string, CVector2D, int) = 0;
    virtual void SetDrawWithFixedScale(bool enabled) = 0;
};

IMenuVSL* menuVSL = nullptr;
CSprite2d g_LogoSprite;
bool g_LogoTried = false;

} // namespace

void* g_menuVSL = nullptr;

bool Branding::HasMenuVSL()
{
    return menuVSL != nullptr;
}

void Branding::Init()
{
    menuVSL = reinterpret_cast<IMenuVSL*>(g_menuVSL);
    if (!menuVSL)
    {
        Log::Error("MenuVSL not available — install libMenuVSL for 3D HQ logo + menu branding");
        return;
    }

    Log::Info("Branding: MenuVSL bound — HQ world logo + menu logo enabled");

    // Load optional official logo PNG from config folder
    if (!g_LogoTried)
    {
        g_LogoTried = true;
        g_LogoSprite.m_pTexture = nullptr;
        std::string path = SSConfig::GetConfigFolder() + "/assets/ss_logo.png";
        void* tex = menuVSL->LoadRwTextureFromFile(path, "ss_logo", true);
        if (tex)
        {
            g_LogoSprite.m_pTexture = tex;
            Log::Info("Branding: loaded logo " + path);
        }
        else
        {
            Log::Info("Branding: no ss_logo.png yet (optional). Place at: " + path);
        }
    }

    // Draw every frame through MenuVSL render path (correct time for fonts/sprites)
    menuVSL->AddOnRender([]() {
        Branding::DrawHQWorldLogo();
        Branding::DrawMenuLogo();
    });
}

void Branding::DrawHQWorldLogo()
{
    if (!menuVSL) return;

    // Same pattern as Danilo PD bases: world text above the HQ position
    CVector pos(
        SecretServiceHQ::m_HQPosition.x,
        SecretServiceHQ::m_HQPosition.y,
        SecretServiceHQ::m_HQPosition.z + 1.2f
    );

    // Only draw when player is somewhat near (save work + match Danilo distance gate)
    if (!SecretServiceHQ::m_PlayerNearHQ)
    {
        // Still show from farther away for visibility (50m)
        // IsPlayerNearHQ is 8m — use a soft check via last known near OR always show
    }

    menuVSL->SetDrawWithFixedScale(false);

    // Main title (gold)
    menuVSL->DrawWorldText(
        "~y~SECRET SERVICE",
        pos,
        CRGBA(255, 215, 0, 255),
        ALIGN_CENTER
    );

    // Subtitle slightly lower
    CVector pos2 = pos;
    pos2.z -= 0.35f;
    menuVSL->DrawWorldText(
        "~w~HQ",
        pos2,
        CRGBA(255, 255, 255, 255),
        ALIGN_CENTER
    );

    menuVSL->SetDrawWithFixedScale(true);
}

void Branding::DrawMenuLogo()
{
    if (!menuVSL) return;
    if (!Menu::m_Visible && Menu::m_NotificationText.empty()) return;

    menuVSL->SetDrawWithFixedScale(true);

    // Top floating header bar (always when menu or notification active)
    const float barX = 40.0f;
    const float barY = 20.0f;
    const float barW = 320.0f;
    const float barH = 56.0f;

    menuVSL->DrawRect(
        CVector2D(barX, barY),
        CVector2D(barW, barH),
        CRGBA(10, 15, 30, 220)
    );

    // Optional PNG logo on the left
    if (g_LogoSprite.m_pTexture)
    {
        menuVSL->DrawSprite(
            &g_LogoSprite,
            CVector2D(barX + 8.0f, barY + 6.0f),
            CVector2D(44.0f, 44.0f)
        );
        menuVSL->DrawString(
            "~y~SECRET SERVICE",
            CVector2D(barX + 60.0f, barY + 14.0f),
            CRGBA(255, 215, 0, 255),
            ALIGN_LEFT
        );
    }
    else
    {
        menuVSL->DrawString(
            "~y~[*] SECRET SERVICE",
            CVector2D(barX + 16.0f, barY + 14.0f),
            CRGBA(255, 215, 0, 255),
            ALIGN_LEFT
        );
    }

    // Small status line
    std::string status = Mod::m_IsAgent
        ? (Mod::m_Enabled ? "~g~ON DUTY" : "~w~OFF DUTY")
        : "~r~NOT RECRUITED";
    menuVSL->DrawString(
        status,
        CVector2D(barX + 16.0f, barY + 34.0f),
        CRGBA(255, 255, 255, 255),
        ALIGN_LEFT
    );
}
