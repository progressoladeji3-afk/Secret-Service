#include "Branding.h"
#include "Log.h"
#include "Config.h"
#include "../SecretServiceHQ.h"
#include "../Menu/Menu.h"
#include "../Mod.h"

#include <mod/amlmod.h>
#include <string>
#include <functional>

// Forward-declared real interface pointer from main.cpp
extern void* g_menuVSL; // opaque; set in main.cpp when MenuVSL is present

namespace {

struct CVector { float x, y, z; CVector(float a, float b, float c):x(a),y(b),z(c){} };
struct CVector2D { float x, y; CVector2D(float a, float b):x(a),y(b){} };
struct CRGBA { unsigned char r,g,b,a; CRGBA(unsigned char R,unsigned char G,unsigned char B,unsigned char A=255):r(R),g(G),b(B),a(A){} };
enum eFontAlignment : unsigned char { ALIGN_CENTER=0, ALIGN_LEFT=1, ALIGN_RIGHT=2 };
struct CSprite2d { void* m_pTexture; };

// Virtual layout matching Danilo IMenuVSL — only call methods we need.
class IMenuVSL {
public:
    void* debug;
    unsigned int deltaTime;
    virtual void* AddWindow() = 0;
    virtual void* GetWindowsPlaceholder() = 0;
    virtual void DrawRect_CRect() = 0;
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
        Log::Info("Branding: MenuVSL not installed — menu uses GXT/notifications only (SAADOX-safe)");
        return;
    }

    Log::Info("Branding: MenuVSL bound — HQ world logo + menu logo + panel enabled");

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

    // Draw every frame through MenuVSL render path
    menuVSL->AddOnRender([]() {
        Branding::DrawHQWorldLogo();
        Branding::DrawMenuLogo();
        Branding::DrawMenuPanel();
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

    menuVSL->DrawWorldText(
        "~y~SECRET SERVICE",
        pos,
        CRGBA(255, 215, 0, 255),
        ALIGN_CENTER
    );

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

    const float barX = 40.0f;
    const float barY = 20.0f;
    const float barW = 320.0f;
    const float barH = 56.0f;

    menuVSL->DrawRect(
        CVector2D(barX, barY),
        CVector2D(barW, barH),
        CRGBA(10, 15, 30, 220)
    );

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

void Branding::DrawMenuPanel()
{
    if (!menuVSL) return;
    if (!Menu::m_Visible || Menu::m_State == MenuState::Closed) return;

    menuVSL->SetDrawWithFixedScale(true);

    const float menuX = Menu::m_MenuX;
    const float menuY = Menu::m_MenuY;
    const float itemW = Menu::m_ItemWidth;
    const float itemH = Menu::m_ItemHeight;
    const size_t n = Menu::m_Items.size();

    float panelHeight = 60.0f + (n * (itemH + 6.0f));

    // Background panel
    menuVSL->DrawRect(
        CVector2D(menuX - 10.0f, menuY - 40.0f),
        CVector2D(itemW + 20.0f, panelHeight),
        CRGBA(15, 20, 30, 230)
    );

    // Title
    std::string title = "SECRET SERVICE";
    if (Menu::m_State == MenuState::Recruitment) title = "RECRUITMENT";
    else if (Menu::m_State == MenuState::Career) title = "CAREER PROFILE";

    menuVSL->DrawString(
        "~y~" + title,
        CVector2D(menuX, menuY - 28.0f),
        CRGBA(255, 215, 0, 255),
        ALIGN_LEFT
    );

    // Items
    for (size_t i = 0; i < n; i++)
    {
        float y = menuY + (i * (itemH + 6.0f));
        bool enabled = Menu::m_Items[i].enabled;

        menuVSL->DrawRect(
            CVector2D(menuX, y),
            CVector2D(itemW, itemH),
            enabled ? CRGBA(30, 45, 70, 255) : CRGBA(40, 40, 40, 180)
        );

        std::string label = Menu::m_Items[i].label;
        // Prefix colour code for readability
        std::string coloured = enabled ? ("~w~" + label) : ("~s~" + label);

        menuVSL->DrawString(
            coloured,
            CVector2D(menuX + 12.0f, y + 14.0f),
            CRGBA(255, 255, 255, 255),
            ALIGN_LEFT
        );
    }

    // Notification strip (when active while menu open)
    if (!Menu::m_NotificationText.empty())
    {
        menuVSL->DrawRect(
            CVector2D(40.0f, 40.0f),
            CVector2D(400.0f, 50.0f),
            CRGBA(0, 0, 0, 200)
        );
        menuVSL->DrawString(
            "~w~" + Menu::m_NotificationText,
            CVector2D(50.0f, 52.0f),
            CRGBA(255, 255, 255, 255),
            ALIGN_LEFT
        );
    }
}
