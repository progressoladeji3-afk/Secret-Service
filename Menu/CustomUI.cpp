#include "CustomUI.h"
#include "../Utils/EmbeddedImages.h"
#include "Menu.h"
#include "../Mod.h"
#include "../Ops.h"
#include "../Hq.h"
#include "../AgentProfile.h"
#include "../SecretServiceHQ.h"
#include "../Utils/Log.h"
#include "../Utils/Branding.h"
#include "../Utils/Config.h"
#include "../Utils/Input.h"
#include "../Utils/CleoFunctions.h"
#include "../Utils/RankAccess.h"

#include "menuvsl/IMenuVSL.h"

#include <string>
#include <vector>
#include <functional>
#include <sys/stat.h>
#include <cstdio>
#include <algorithm>

struct RwTexture;

extern bool* userPaused;
extern bool* codePaused;

static bool IsGamePaused()
{
    return (userPaused && *userPaused) || (codePaused && *codePaused);
}

// Movable panel (fixed dimensions; header remains the drag handle)
static float g_PX = 480.0f;
static float g_PY = 40.0f;
static float g_PW = 500.0f;
static float g_PH = 460.0f;

static const CRGBA COL_NAVY(8, 22, 60, 255);
static const CRGBA COL_NAVY_ROW(14, 34, 82, 240);
static const CRGBA COL_NAVY_ROW2(10, 28, 70, 240);
static const CRGBA COL_GOLD(255, 200, 40, 255);
static const CRGBA COL_GOLD_DIM(210, 170, 40, 255);
static const CRGBA COL_WHITE(255, 255, 255, 255);
static const CRGBA COL_MUTED(160, 175, 200, 255);
static const CRGBA COL_GREEN(60, 200, 100, 255);
static const CRGBA COL_RED(210, 70, 70, 255);
static const CRGBA COL_BTN_BLUE(40, 90, 180, 255);
static const CRGBA COL_BORDER(255, 200, 40, 255);
static const CRGBA COL_LOCKED(110, 115, 130, 255);
static const CRGBA COL_GREY_RANK(100, 105, 120, 255);

struct HitBtn
{
    float x, y, w, h;
    std::function<void()> onClick;
};

static std::vector<HitBtn> g_Hits;
static bool g_Pressing = false;
static float g_PressX = 0, g_PressY = 0;
static bool g_ExtraTried = false;
static int g_MainPage = 0;

// Header dragging only; panel dimensions remain fixed.
static bool g_PanelDragging = false;
static float g_PanelDragOffX = 0, g_PanelDragOffY = 0;

static CSprite2d g_AgentSprite;
static CSprite2d g_RecruitSprite;
static bool g_RecruitOk = false;
static CSprite2d g_MissionSprite;
static bool g_AgentOk = false;
static bool g_MissionOk = false;

static const char* RANK_NAMES[8] = {
    "Junior Agent",
    "Special Agent",
    "Senior Special Agent",
    "Sup. Special Agent",
    "Assistant Director",
    "Deputy Director",
    "Director",
    "Director General"
};

static IMenuVSL* MV()
{
    return reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
}

static void ClearHits() { g_Hits.clear(); }

static void AddHit(float x, float y, float w, float h, std::function<void()> fn)
{
    g_Hits.push_back({ x, y, w, h, std::move(fn) });
}

static bool PointIn(float px, float py, float x, float y, float w, float h)
{
    return px >= x && px <= x + w && py >= y && py <= y + h;
}

static void ClampPanelPosition()
{
    if (g_PX < 4.0f) g_PX = 4.0f;
    if (g_PY < 4.0f) g_PY = 4.0f;
    if (g_PX > 2000.0f) g_PX = 2000.0f;
    if (g_PY > 1200.0f) g_PY = 1200.0f;
}

// Small icons built from rectangles, so no extra image files are needed.
enum class Icon { None, Person, Shield, People, Target, Briefcase, Flag, Car, Radio, Lock, Document, Gear, Info };

static void DrawIcon(Icon icon, float cx, float cy, CRGBA c, CRGBA bg)
{
    auto* mv = MV();
    if (!mv || icon == Icon::None) return;
    auto R = [&](float x, float y, float w, float h, CRGBA col) {
        mv->DrawRect(CVector2D(cx + x, cy + y), CVector2D(w, h), col);
    };
    switch (icon)
    {
    case Icon::Person:
        R(-5, -14, 10, 11, c); R(-9, -1, 18, 4, c); R(-13, 3, 26, 11, c);
        R(-2, 3, 4, 9, bg); // tie
        break;
    case Icon::Shield:
        R(-12, -14, 24, 14, c); R(-9, 0, 18, 6, c); R(-5, 6, 10, 5, c); R(-2, 11, 4, 3, c);
        R(-2, -10, 4, 14, bg); R(-7, -5, 14, 4, bg);
        break;
    case Icon::People:
        R(-13, -9, 8, 8, c); R(-15, 2, 12, 10, c);
        R(5, -9, 8, 8, c);   R(3, 2, 12, 10, c);
        R(-4, -14, 8, 8, c); R(-7, -3, 14, 17, c);
        break;
    case Icon::Target:
        R(-11, -11, 22, 3, c); R(-11, 8, 22, 3, c); R(-11, -8, 3, 16, c); R(8, -8, 3, 16, c);
        R(-1.5f, -15, 3, 11, c); R(-1.5f, 4, 3, 11, c); R(-15, -1.5f, 11, 3, c); R(4, -1.5f, 11, 3, c);
        break;
    case Icon::Briefcase:
        R(-6, -13, 12, 3, c); R(-6, -10, 3, 4, c); R(3, -10, 3, 4, c);
        R(-14, -6, 28, 18, c); R(-14, 1, 28, 2, bg); R(-3, -1, 6, 6, c);
        break;
    case Icon::Flag:
        R(-11, -14, 3, 28, c); R(-8, -13, 20, 13, c); R(12, -10, 3, 7, c);
        break;
    case Icon::Car:
        R(-8, -10, 16, 8, c); R(-5, -8, 10, 4, bg); R(-14, -2, 28, 9, c);
        R(-11, 7, 6, 5, c); R(5, 7, 6, 5, c);
        break;
    case Icon::Radio:
        R(3, -15, 3, 8, c); R(-8, -7, 16, 21, c);
        R(-5, -4, 10, 5, bg); R(-5, 4, 10, 2, bg); R(-5, 8, 10, 2, bg);
        break;
    case Icon::Lock:
        R(-7, -12, 14, 3, c); R(-7, -9, 3, 9, c); R(4, -9, 3, 9, c);
        R(-11, -1, 22, 15, c); R(-2, 3, 4, 7, bg);
        break;
    case Icon::Document:
        R(-10, -14, 20, 28, c); R(-6, -8, 12, 2, bg); R(-6, -2, 12, 2, bg); R(-6, 4, 12, 2, bg);
        break;
    case Icon::Gear:
        R(-4, -14, 8, 28, c); R(-14, -4, 28, 8, c); R(-10, -10, 20, 20, c); R(-4, -4, 8, 8, bg);
        break;
    case Icon::Info:
        R(-3, -13, 6, 6, c); R(-3, -3, 6, 16, c);
        break;
    default: break;
    }
}

static void DrawFrame()
{
    auto* mv = MV();
    if (!mv) return;
    mv->DrawRect(CVector2D(g_PX - 3, g_PY - 3), CVector2D(g_PW + 6, g_PH + 6), COL_BORDER);
    mv->DrawRect(CVector2D(g_PX, g_PY), CVector2D(g_PW, g_PH), COL_NAVY);
    mv->DrawRect(CVector2D(g_PX, g_PY), CVector2D(g_PW, 3.0f), COL_GOLD);
    mv->DrawRect(CVector2D(g_PX, g_PY + g_PH - 3.0f), CVector2D(g_PW, 3.0f), COL_GOLD_DIM);

    // Thin inner border with heavier corner brackets
    const float l = g_PX + 4, t = g_PY + 4, r = g_PX + g_PW - 4, b = g_PY + g_PH - 4;
    mv->DrawRect(CVector2D(l, t), CVector2D(1.5f, b - t), COL_GOLD_DIM);
    mv->DrawRect(CVector2D(r - 1.5f, t), CVector2D(1.5f, b - t), COL_GOLD_DIM);
    mv->DrawRect(CVector2D(l, b - 5), CVector2D(18, 5), COL_GOLD);
    mv->DrawRect(CVector2D(l, b - 18), CVector2D(5, 18), COL_GOLD);
    mv->DrawRect(CVector2D(r - 18, b - 5), CVector2D(18, 5), COL_GOLD);
    mv->DrawRect(CVector2D(r - 5, b - 18), CVector2D(5, 18), COL_GOLD);
}

static void DrawSlashes(float x, float y)
{
    auto* mv = MV();
    if (!mv) return;
    for (int s = 0; s < 2; ++s)
        for (int i = 0; i < 14; ++i)
            mv->DrawRect(CVector2D(x + s * 17.0f + (13 - i) * 1.4f, y + i * 2.5f),
                         CVector2D(9.0f, 2.8f), COL_GOLD);
}

static void DrawHeader(const char* title, const char* subtitle)
{
    auto* mv = MV();
    if (!mv) return;

    // Header band is the drag handle
    mv->DrawRect(CVector2D(g_PX, g_PY + 3), CVector2D(g_PW, 58.0f), CRGBA(6, 16, 48, 255));

    CSprite2d* logo = Branding::GetLogoSprite();
    if (logo && logo->m_pTexture)
        mv->DrawSprite(logo, CVector2D(g_PX + 8, g_PY + 4), CVector2D(56, 56));
    else
        DrawIcon(Icon::Shield, g_PX + 36, g_PY + 32, COL_GOLD, COL_NAVY);

    mv->DrawString(title, CVector2D(g_PX + 72, g_PY + 10), COL_WHITE, ALIGN_LEFT);
    if (subtitle && subtitle[0])
        mv->DrawString(subtitle, CVector2D(g_PX + 72, g_PY + 34), COL_GOLD, ALIGN_LEFT);

    DrawSlashes(g_PX + g_PW - 62, g_PY + 10);

    mv->DrawRect(CVector2D(g_PX + 8, g_PY + 62), CVector2D(g_PW - 16, 2.0f), COL_GOLD_DIM);
    mv->DrawRect(CVector2D(g_PX + 8, g_PY + 65), CVector2D(g_PW - 16, 1.0f), COL_GOLD_DIM);
}

// Row of a two-column information table
static void DrawField(float x, float y, float valueOffset, const char* label,
                      const std::string& value, CRGBA valueColor, float width)
{
    auto* mv = MV();
    if (!mv) return;
    mv->DrawString(label, CVector2D(x, y), COL_WHITE, ALIGN_LEFT);
    mv->DrawString(value, CVector2D(x + valueOffset, y), valueColor, ALIGN_LEFT);
    mv->DrawRect(CVector2D(x, y + 22), CVector2D(width, 1.0f), CRGBA(60, 90, 160, 200));
}

// Main title WHITE, subtitle YELLOW; locked shows a padlock and the required rank
static void DrawMenuItem(float& y, bool alt, const char* title, const char* yellowSub,
                         bool locked, const char* lockRank, std::function<void()> onClick,
                         float rowHeight = 54.0f, float rowGap = 6.0f, Icon icon = Icon::None)
{
    auto* mv = MV();
    if (!mv) return;

    const float rx = g_PX + 12;
    const float rw = g_PW - 24;
    const float rh = rowHeight;

    // Highlight the row while a finger is on it
    bool held = !locked && g_Pressing && !g_PanelDragging &&
                PointIn(g_PressX, g_PressY, rx, y, rw, rh);

    CRGBA bg = locked ? CRGBA(25, 28, 40, 240)
             : held ? CRGBA(130, 100, 20, 250)
             : (alt ? COL_NAVY_ROW2 : COL_NAVY_ROW);
    CRGBA edge = locked ? COL_LOCKED : COL_GOLD;
    CRGBA iconBg = CRGBA(6, 16, 48, 255);

    mv->DrawRect(CVector2D(rx, y), CVector2D(rw, rh), bg);
    mv->DrawRect(CVector2D(rx, y), CVector2D(4.0f, rh), edge);
    mv->DrawRect(CVector2D(rx + rw - 4.0f, y), CVector2D(4.0f, rh), edge);
    mv->DrawRect(CVector2D(rx + 4, y + rh - 1.5f), CVector2D(rw - 8, 1.5f), edge);

    const float iconBox = 42.0f;
    const float boxY = y + (rh - iconBox) * 0.5f;
    mv->DrawRect(CVector2D(rx + 10, boxY), CVector2D(iconBox, iconBox), iconBg);
    mv->DrawRect(CVector2D(rx + 10, boxY), CVector2D(iconBox, 2.0f), edge);
    DrawIcon(locked ? Icon::Lock : icon, rx + 10 + iconBox * 0.5f, boxY + iconBox * 0.5f + 1,
             edge, iconBg);

    const float textX = rx + 62;
    const float textY = y + rh * 0.5f - 24.0f;
    mv->DrawString(title, CVector2D(textX, textY), locked ? COL_LOCKED : COL_WHITE, ALIGN_LEFT);

    if (locked)
    {
        std::string sub = std::string("~y~[LOCK] ") + (lockRank ? lockRank : "Higher rank");
        mv->DrawString(sub, CVector2D(textX, textY + 24), COL_GOLD, ALIGN_LEFT);
    }
    else if (yellowSub && yellowSub[0])
    {
        mv->DrawString(yellowSub, CVector2D(textX, textY + 24), COL_GOLD, ALIGN_LEFT);
    }

    if (!locked && onClick)
        AddHit(rx, y, rw, rh, std::move(onClick));

    y += rh + rowGap;
}

static void DrawMainMenuItem(float& y, bool alt, const char* title, const char* yellowSub,
                             bool locked, const char* lockRank, std::function<void()> onClick,
                             Icon icon)
{
    DrawMenuItem(y, alt, title, yellowSub, locked, lockRank, std::move(onClick), 76.0f, 10.0f, icon);
}

static void DrawButton(float x, float y, float w, float h, const char* label, CRGBA bg,
                       std::function<void()> onClick, CRGBA textColor = COL_WHITE)
{
    auto* mv = MV();
    if (!mv) return;
    mv->DrawRect(CVector2D(x - 2, y - 2), CVector2D(w + 4, h + 4), COL_GOLD_DIM);
    mv->DrawRect(CVector2D(x, y), CVector2D(w, h), bg);
    mv->DrawString(label, CVector2D(x + w * 0.5f, y + h * 0.24f), textColor, ALIGN_CENTER);
    AddHit(x, y, w, h, std::move(onClick));
}

static void DrawTextLine(float x, float y, const char* t, CRGBA c)
{
    if (auto* mv = MV())
        mv->DrawString(t, CVector2D(x, y), c, ALIGN_LEFT);
}

static void DrawMain()
{
    ClearHits();
    DrawFrame();
    // White title, short gold tagline so "DEFEND" never clips
    DrawHeader("~w~U.S. SECRET SERVICE", "~y~PROTECT - SERVE - DEFEND");

    auto* mv = MV();
    if (!mv) return;

    // Author credit, smaller, beside the tagline
    const CVector2D font = mv->GetFontScale();
    mv->SetFontScale(font.x * 0.65f, font.y * 0.65f);
    mv->DrawString("~w~by Z.Y.L", CVector2D(g_PX + g_PW - 50, g_PY + 43), COL_WHITE, ALIGN_CENTER);
    mv->ResetFontScale();

    // CAREER COMMAND banner
    mv->DrawRect(CVector2D(g_PX + 12, g_PY + 70), CVector2D(g_PW - 24, 30.0f), CRGBA(20, 45, 105, 255));
    mv->DrawRect(CVector2D(g_PX + 12, g_PY + 70), CVector2D(g_PW - 24, 3.0f), COL_GOLD);
    mv->DrawRect(CVector2D(g_PX + 12, g_PY + 97), CVector2D(g_PW - 24, 3.0f), COL_GOLD);
    mv->DrawString("~w~CAREER COMMAND", CVector2D(g_PX + g_PW * 0.5f, g_PY + 74), COL_WHITE, ALIGN_CENTER);

    float y = g_PY + 108;
    const float navY = g_PY + g_PH - 48.0f;

    mv->DrawString("Integrity. Vigilance. Excellence.",
                   CVector2D(g_PX + g_PW * 0.5f, g_PY + 372), COL_MUTED, ALIGN_CENTER);
    mv->DrawRect(CVector2D(g_PX + 12, g_PY + 400), CVector2D(g_PW - 24, 2.0f), COL_GOLD_DIM);
    std::string page = "PAGE " + std::to_string(g_MainPage + 1) + " / 4";
    mv->DrawString(page, CVector2D(g_PX + g_PW * 0.5f, navY + 8), COL_GOLD, ALIGN_CENTER);

    if (g_MainPage == 0)
    {
        // PAGE 1 — three Junior-unlocked entries
        bool p = RankAccess::Can(SSFeature::AgentProfile);
        DrawMainMenuItem(y, false, "~w~1. AGENT PROFILE", "~y~Name, rank and ID",
                     !p, RankAccess::RequiredRankName(SSFeature::AgentProfile),
                     []() { Menu::OpenProfile(); }, Icon::Person);

        // Duty moved to #2
        if (RankAccess::IsAgent())
        {
            bool duty = RankAccess::Can(SSFeature::DutyToggle);
            if (Mod::m_Enabled)
            {
                DrawMainMenuItem(y, true, "~w~2. GO OFF DUTY", "~y~Stand down from service",
                             !duty, RankAccess::RequiredRankName(SSFeature::DutyToggle),
                             []() { Mod::ToggleDuty(false); Menu::ShowNotification("Off duty."); }, Icon::Shield);
            }
            else
            {
                DrawMainMenuItem(y, true, "~w~2. GO ON DUTY", "~y~Report for duty",
                             !duty, RankAccess::RequiredRankName(SSFeature::DutyToggle),
                             []() { Mod::ToggleDuty(true); Menu::ShowNotification("On duty."); }, Icon::Shield);
            }
        }
        else
        {
            DrawMainMenuItem(y, true, "~w~2. RECRUITMENT", "~y~Join the Service",
                         false, "",
                         []() { Menu::OpenRecruitment(); }, Icon::People);
        }

        // #3 basic patrol / assignments info (Junior can open)
        bool basic = RankAccess::Can(SSFeature::BasicAssignments);
        DrawMainMenuItem(y, false, "~w~3. SECURITY PATROL", "~y~Junior field jobs",
                     !basic, RankAccess::RequiredRankName(SSFeature::BasicAssignments),
                     []() { Menu::OpenAssignment(); }, Icon::Target);

        DrawButton(g_PX + 12, navY, 100, 34, "~w~EXIT", CRGBA(50, 55, 75, 255), []() { Menu::Close(); });
        DrawButton(g_PX + g_PW - 122, navY, 110, 34, "~w~NEXT >", COL_BTN_BLUE, []() { g_MainPage = 1; });
    }
    else if (g_MainPage == 1)
    {
        bool a = RankAccess::Can(SSFeature::AvailableAssignments);
        DrawMainMenuItem(y, false, "~w~4. ASSIGNMENTS", "~y~Available missions",
                     !a, RankAccess::RequiredRankName(SSFeature::AvailableAssignments),
                     []() { Menu::OpenAssignment(); }, Icon::Briefcase);

        bool act = RankAccess::Can(SSFeature::ActiveAssignment);
        DrawMainMenuItem(y, true, "~w~5. ACTIVE ASSIGNMENT", "~y~Current operation",
                     !act, RankAccess::RequiredRankName(SSFeature::ActiveAssignment),
                     []() { Menu::OpenAssignment(); }, Icon::Flag);

        bool vip = RankAccess::Can(SSFeature::VipEscort);
        DrawMainMenuItem(y, false, "~w~6. VIP PROTECTION", "~y~Escort and motorcade",
                     !vip, RankAccess::RequiredRankName(SSFeature::VipEscort),
                     []() { Menu::ShowNotification("VIP Protection — coming soon"); }, Icon::Car);

        DrawButton(g_PX + 12, navY, 110, 34, "~w~< PREV", COL_BTN_BLUE, []() { g_MainPage = 0; });
        DrawButton(g_PX + g_PW - 122, navY, 110, 34, "~w~NEXT >", COL_BTN_BLUE, []() { g_MainPage = 2; });
    }
    else if (g_MainPage == 2)
    {
        bool team = RankAccess::Can(SSFeature::SecurityTeam);
        DrawMainMenuItem(y, false, "~w~7. SECURITY TEAM", "~y~Bodyguards and commands",
                     !team, RankAccess::RequiredRankName(SSFeature::SecurityTeam),
                     []() { Menu::ShowNotification("Security Team — coming soon"); }, Icon::People);

        bool veh = RankAccess::Can(SSFeature::VehicleManagement);
        DrawMainMenuItem(y, true, "~w~8. VEHICLES", "~y~Garage and convoy",
                     !veh, RankAccess::RequiredRankName(SSFeature::VehicleManagement),
                     []() { Menu::ShowNotification("Vehicle Management — coming soon"); }, Icon::Car);

        bool radio = RankAccess::Can(SSFeature::RadioDispatch);
        DrawMainMenuItem(y, false, "~w~9. RADIO DISPATCH", "~y~Alerts and orders",
                     !radio, RankAccess::RequiredRankName(SSFeature::RadioDispatch),
                     []() { Menu::OpenRadio(); }, Icon::Radio);

        DrawButton(g_PX + 12, navY, 110, 34, "~w~< PREV", COL_BTN_BLUE, []() { g_MainPage = 1; });
        DrawButton(g_PX + g_PW - 122, navY, 110, 34, "~w~NEXT >", COL_BTN_BLUE, []() { g_MainPage = 3; });
    }
    else
    {
        DrawMainMenuItem(y, false, "~w~10. DEPARTMENT SERVICES", "~y~Services and support",
                     !RankAccess::IsAgent(), "Junior Agent",
                     []() { Menu::OpenDeptServices(); }, Icon::Shield);

        DrawButton(g_PX + 12, navY, 110, 34, "~w~< PREV", COL_BTN_BLUE, []() { g_MainPage = 2; });
        DrawButton(g_PX + g_PW - 112, navY, 100, 34, "~w~EXIT", CRGBA(50, 55, 75, 255), []() { Menu::Close(); });
    }
}

static void DrawRecruitment()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~w~RECRUITMENT", "~y~RECRUITMENT CENTER");

    auto* mv = MV();
    if (!mv) return;

    const float picX = g_PX + 6, picY = g_PY + 68, picW = 270, picH = 322;
    if (g_RecruitOk && g_RecruitSprite.m_pTexture)
        mv->DrawSprite(&g_RecruitSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        DrawIcon(Icon::Person, picX + 100, picY + picH * 0.5f, COL_GOLD_DIM, COL_NAVY);

    const float tx = g_PX + 226;
    DrawTextLine(tx, g_PY + 76, "~y~JOIN THE SERVICE", COL_GOLD);
    DrawTextLine(tx, g_PY + 108, "~w~Serve your country.", COL_WHITE);
    DrawTextLine(tx, g_PY + 130, "~w~Protect leaders.", COL_WHITE);
    mv->DrawRect(CVector2D(tx, g_PY + 160), CVector2D(g_PX + g_PW - 16 - tx, 2.0f), COL_GOLD_DIM);
    DrawTextLine(tx, g_PY + 170, "~y~Requirements:", COL_GOLD);
    DrawTextLine(tx, g_PY + 196, "~w~- Good conduct", COL_WHITE);
    DrawTextLine(tx, g_PY + 218, "~w~- Security clearance", COL_WHITE);
    DrawTextLine(tx, g_PY + 250, "~y~Start rank:", COL_GOLD);
    DrawTextLine(tx, g_PY + 272, "~w~Junior Agent", COL_WHITE);
    DrawTextLine(tx, g_PY + 316, "Integrity. Vigilance.", COL_MUTED);
    DrawTextLine(tx, g_PY + 338, "Excellence.", COL_MUTED);

    float by = g_PY + g_PH - 60;
    if (Mod::m_IsAgent)
    {
        DrawTextLine(g_PX + 16, by - 30, "~g~Already an agent.", COL_GREEN);
        DrawButton(g_PX + 16, by, 130, 38, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
    }
    else
    {
        DrawButton(g_PX + 40, by, 200, 40, "APPLY NOW", COL_GOLD, []() {
            if (SecretServiceHQ::IsWaitingForRecruitChoice())
                SecretServiceHQ::AcceptRecruitment();
            else
                Mod::JoinAgency();
            Menu::ShowNotification("Welcome, Junior Agent.");
            Menu::OpenMain();
        }, CRGBA(8, 22, 60, 255));
        DrawButton(g_PX + g_PW - 220, by, 180, 40, "~w~CANCEL", COL_NAVY_ROW, []() {
            if (SecretServiceHQ::IsWaitingForRecruitChoice())
            {
                SecretServiceHQ::DeclineRecruitment();
                Menu::Close();
            }
            else
                Menu::OpenMain();
        });
    }
}

static void DrawProfile()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~w~CAREER PROFILE", "~y~AGENT INFORMATION");

    auto* mv = MV();
    if (!mv) return;

    float picX = g_PX + 16, picY = g_PY + 76, picW = 92, picH = 115;
    mv->DrawRect(CVector2D(picX - 3, picY - 3), CVector2D(picW + 6, picH + 6), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(20, 30, 55, 255));
    if (g_AgentOk && g_AgentSprite.m_pTexture)
        mv->DrawSprite(&g_AgentSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        DrawIcon(Icon::Person, picX + picW * 0.5f, picY + picH * 0.5f, COL_GOLD_DIM, CRGBA(20, 30, 55, 255));

    float tx = picX + picW + 14;
    if (!RankAccess::Can(SSFeature::AgentProfile))
    {
        DrawTextLine(tx, g_PY + 90, "~r~No profile.", COL_RED);
        DrawTextLine(tx, g_PY + 115, "~w~Enlist first.", COL_MUTED);
    }
    else
    {
        const float fw = g_PX + g_PW - 16 - tx;
        const int rank = RankAccess::RankIndex();
        DrawField(tx, g_PY + 72, 92, "Name:", AgentProfile::m_AgentName, COL_GOLD, fw);
        DrawField(tx, g_PY + 96, 92, "Rank:", RANK_NAMES[rank >= 0 && rank < 8 ? rank : 0], COL_GOLD, fw);
        DrawField(tx, g_PY + 120, 92, "ID:", "USSS-" + std::to_string(1000 + AgentProfile::m_Reputation), COL_GOLD, fw);
        DrawField(tx, g_PY + 144, 92, "Status:", Mod::m_Enabled ? "ON DUTY" : "OFF DUTY",
                  Mod::m_Enabled ? COL_GREEN : COL_WHITE, fw);
        DrawField(tx, g_PY + 168, 92, "Rep:", std::to_string(AgentProfile::m_Reputation), COL_GOLD, fw);
    }

    // Rank ladder — current highlighted gold/white, others grey
    float ry = g_PY + 196;
    mv->DrawRect(CVector2D(g_PX + 12, ry - 2), CVector2D(g_PW - 24, 2.0f), COL_GOLD_DIM);
    ry += 2.0f;
    DrawTextLine(g_PX + 14, ry, "~w~CAREER RANKS", COL_WHITE);
    ry += 22.0f;
    int cur = RankAccess::RankIndex();
    for (int i = 0; i < 8; ++i)
    {
        bool isCurrent = (cur == i);
        bool reached = (cur >= i && cur >= 0);
        CRGBA c = isCurrent ? COL_GOLD : (reached ? COL_MUTED : COL_GREY_RANK);
        std::string line = isCurrent
            ? (std::string("~y~> ") + RANK_NAMES[i] + "  (YOU)")
            : (std::string("  ") + RANK_NAMES[i]);
        DrawTextLine(g_PX + 18, ry, line.c_str(), c);
        ry += 20.0f;
    }

    DrawButton(g_PX + 14, g_PY + g_PH - 52, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawAssignment()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~w~ASSIGNMENTS", "~y~OPERATIONS");

    auto* mv = MV();
    if (!mv) return;

    const float picX = g_PX + 16, picY = g_PY + 68, picW = g_PW - 32, picH = 156;
    if (g_MissionOk && g_MissionSprite.m_pTexture)
        mv->DrawSprite(&g_MissionSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        DrawIcon(Icon::Car, picX + picW * 0.5f, picY + picH * 0.5f, COL_GOLD_DIM, COL_NAVY);

    float ty = picY + picH + 6;

    if (!RankAccess::Can(SSFeature::BasicAssignments))
    {
        DrawTextLine(g_PX + 16, ty, "~r~Join as Junior Agent", COL_RED);
    }
    else if (!Mod::m_Enabled)
    {
        DrawTextLine(g_PX + 16, ty, "~w~No active operation.", COL_WHITE);
        DrawTextLine(g_PX + 16, ty + 26, "~y~Go ON DUTY first.", COL_GOLD);
    }
    else if (!Ops::HasAssignment())
    {
        DrawTextLine(g_PX + 16, ty, "~w~No active operation.", COL_WHITE);
        DrawTextLine(g_PX + 16, ty + 26, "~y~Wait for the dispatch call.", COL_GOLD);
    }
    else
    {
        const float fw = g_PW - 32;
        DrawField(g_PX + 16, ty, 140, "Operation:", "Square Watch", COL_WHITE, fw);
        DrawField(g_PX + 16, ty + 30, 140, "Location:", "Pershing Square", COL_WHITE, fw);
        DrawField(g_PX + 16, ty + 60, 140, "Objective:", Ops::Objective(), COL_WHITE, fw);
        DrawField(g_PX + 16, ty + 90, 140, "Status:", Ops::Status(), COL_GREEN, fw);
    }

    DrawButton(g_PX + 14, g_PY + g_PH - 58, 100, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawRadio()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~w~RADIO DISPATCH", "~y~COMMUNICATIONS");

    float y = g_PY + 80;
    if (!RankAccess::Can(SSFeature::RadioDispatch))
    {
        DrawTextLine(g_PX + 14, y, "~y~[LOCK] Required:", COL_GOLD);
        DrawTextLine(g_PX + 14, y + 24,
            RankAccess::RequiredRankName(SSFeature::RadioDispatch), COL_WHITE);
    }
    else
    {
        DrawTextLine(g_PX + 14, y, "~g~Channel open.", COL_GREEN);
        DrawTextLine(g_PX + 14, y + 28, "~w~Dispatch online.", COL_WHITE);
        DrawButton(g_PX + 14, y + 70, 160, 36, "~w~ACKNOWLEDGE", COL_BTN_BLUE, []() {
            Menu::ShowNotification("Copy that, Dispatch.");
        });
    }

    DrawButton(g_PX + 14, g_PY + g_PH - 58, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawDept()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~w~DEPARTMENT SERVICES", "~y~SERVICES AND SUPPORT");

    float y = g_PY + 76;
    if (!RankAccess::IsAgent())
    {
        DrawTextLine(g_PX + 14, y, "~r~Join as Junior Agent", COL_RED);
    }
    else
    {
        DrawMenuItem(y, false, "~w~Security Briefings", "~y~Latest security updates",
                     false, "", []() { Menu::ShowNotification("Briefings — soon"); }, 54.0f, 6.0f, Icon::Document);
        DrawMenuItem(y, true, "~w~Training Programs", "~y~Preview next rank kit (test)",
                     false, "", []() { Mod::PreviewNextKit(); Menu::Close(); }, 54.0f, 6.0f, Icon::Target);
        DrawMenuItem(y, false, "~w~Equipment Access", "~y~Wear your rank uniform and guns",
                     false, "", []() { Mod::WearSuit(); Menu::Close(); }, 54.0f, 6.0f, Icon::Gear);
        DrawMenuItem(y, true, "~w~Special Transport", "~y~Place next HQ item here (setup)",
                     false, "", []() { Hq::PlaceNext(); Menu::Close(); }, 54.0f, 6.0f, Icon::Car);
        DrawMenuItem(y, false, "~w~Emergency Support", "~y~Immediate assistance",
                     false, "", []() { Menu::ShowNotification("Emergency support — soon"); }, 54.0f, 6.0f, Icon::Radio);
    }

    DrawButton(g_PX + 14, g_PY + g_PH - 52, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawAgentCmds()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~w~AGENT COMMANDS", "~y~DUTY AND OPTIONS");

    float y = g_PY + 80;
    if (!RankAccess::Can(SSFeature::DutyToggle))
    {
        DrawTextLine(g_PX + 14, y, "~r~Not an agent yet.", COL_RED);
    }
    else
    {
        if (Mod::m_Enabled)
            DrawMenuItem(y, false, "~w~GO OFF DUTY", "~y~Stand down",
                         false, "", []() { Mod::ToggleDuty(false); }, 54.0f, 6.0f, Icon::Shield);
        else
            DrawMenuItem(y, false, "~w~GO ON DUTY", "~y~Report for duty",
                         false, "", []() { Mod::ToggleDuty(true); }, 54.0f, 6.0f, Icon::Shield);

        DrawMenuItem(y, true, "~w~OPEN PROFILE", "~y~Career file",
                     false, "", []() { Menu::OpenProfile(); }, 54.0f, 6.0f, Icon::Person);

        DrawMenuItem(y, false, "~w~ABOUT", "~y~Mod credits",
                     false, "", []() { Mod::ShowCredits(); }, 54.0f, 6.0f, Icon::Info);
    }

    DrawButton(g_PX + 14, g_PY + g_PH - 58, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

void CustomUI::Init()
{
    g_ExtraTried = false;
    g_AgentOk = false;
    g_MissionOk = false;
    g_RecruitOk = false;
    g_MainPage = 0;
    g_PanelDragging = false;
    g_Pressing = false;
    Log::Info("CustomUI::Init — fixed-size draggable panel + rank ladder");
}

static void* LoadTexSafe(IMenuVSL* mv, const std::string& path, const char* name)
{
    struct stat st;
    if (stat(path.c_str(), &st) != 0) return nullptr;
    if (st.st_size > 400 * 1024) return nullptr;
    try { return mv->LoadRwTextureFromFile(path, name, true); }
    catch (...) { return nullptr; }
}

void CustomUI::TryLoadExtraTextures()
{
    if (g_ExtraTried) return;
    auto* mv = MV();
    if (!mv) return;
    g_ExtraTried = true;

    std::string base = SSConfig::GetConfigFolder() + "/assets/";
    mkdir(base.c_str(), 0777);

    // The pictures are built into the mod and unpacked here, so nothing has to be copied by hand.
    auto load = [&](const char* file, const unsigned char* data, size_t size,
                    const char* name, CSprite2d& sprite, bool& ok) {
        const std::string path = base + file;
        struct stat st;
        if (stat(path.c_str(), &st) != 0 || (size_t)st.st_size != size)
        {
            if (FILE* f = fopen(path.c_str(), "wb"))
            {
                fwrite(data, 1, size, f);
                fclose(f);
            }
        }
        if (void* t = LoadTexSafe(mv, path, name))
        {
            sprite.m_pTexture = reinterpret_cast<RwTexture*>(t);
            ok = true;
        }
        else
            Log::Error("Picture not loaded: " + path);
    };

    load("ss_agent.png", ss_agent_png, sizeof(ss_agent_png), "ss_agent", g_AgentSprite, g_AgentOk);
    load("ss_recruit.png", ss_recruit_png, sizeof(ss_recruit_png), "ss_recruit", g_RecruitSprite, g_RecruitOk);
    load("ss_mission.png", ss_mission_png, sizeof(ss_mission_png), "ss_mission", g_MissionSprite, g_MissionOk);
}

void CustomUI::Update(int dt)
{
    if (!Menu::m_Visible) return;
    if (!MV()) return;
    if (IsGamePaused())
    {
        // Discard an in-progress gesture while GTA's pause/map screen is active.
        g_Pressing = false;
        g_PanelDragging = false;
        return;
    }

    float tx, ty;
    Input::GetTouchMenu(tx, ty);
    bool down = Input::IsTouchDown();

    // The header is the only draggable area. The panel has no resize controls.
    bool inHeader = PointIn(tx, ty, g_PX, g_PY, g_PW, 62.0f);

    if (down && !g_Pressing)
    {
        g_Pressing = true;
        g_PressX = tx;
        g_PressY = ty;

        if (inHeader)
        {
            g_PanelDragging = true;
            g_PanelDragOffX = tx - g_PX;
            g_PanelDragOffY = ty - g_PY;
        }
    }

    if (down && g_Pressing && g_PanelDragging)
    {
        g_PX = tx - g_PanelDragOffX;
        g_PY = ty - g_PanelDragOffY;
        ClampPanelPosition();
    }

    if (!down && g_Pressing)
    {
        bool wasDragging = g_PanelDragging;
        g_PanelDragging = false;
        g_Pressing = false;

        if (!wasDragging)
        {
            float dx = tx - g_PressX;
            float dy = ty - g_PressY;
            if (dx * dx + dy * dy < 30 * 30)
            {
                for (auto it = g_Hits.rbegin(); it != g_Hits.rend(); ++it)
                {
                    if (PointIn(tx, ty, it->x, it->y, it->w, it->h))
                    {
                        if (it->onClick) it->onClick();
                        break;
                    }
                }
            }
        }
    }
}

void CustomUI::Draw()
{
    if (!Menu::m_Visible) return;
    if (IsGamePaused()) return;
    auto* mv = MV();
    if (!mv) return;

    mv->SetDrawWithFixedScale(true);

    switch (Menu::m_State)
    {
    case MenuState::Main:          DrawMain(); break;
    case MenuState::Recruitment:   DrawRecruitment(); break;
    case MenuState::Profile:       DrawProfile(); break;
    case MenuState::Assignment:    DrawAssignment(); break;
    case MenuState::Radio:         DrawRadio(); break;
    case MenuState::DeptServices:  DrawDept(); break;
    case MenuState::AgentCommands: DrawAgentCmds(); break;
    default: break;
    }
}
