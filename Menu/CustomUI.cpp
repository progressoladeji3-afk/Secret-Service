#include "CustomUI.h"
#include "Menu.h"
#include "../Mod.h"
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
#include <algorithm>
#include <cmath>
#include <cstring>

struct RwTexture;

// Wider defaults so long rank text fits; panel is movable/resizable
static float g_PX = 420.0f;
static float g_PY = 30.0f;
static float g_PW = 520.0f;
static float g_PH = 500.0f;

static const float PANEL_MIN_W = 380.0f;
static const float PANEL_MAX_W = 720.0f;
static const float PANEL_MIN_H = 400.0f;
static const float PANEL_MAX_H = 680.0f;

static const CRGBA COL_NAVY(8, 22, 60, 250);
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
static int g_ExtraTexDelay = 2500;
static bool g_ExtraTried = false;
static int g_MainPage = 0;

static bool g_PanelDragging = false;
static bool g_PanelResizing = false;
static float g_PanelDragOffX = 0, g_PanelDragOffY = 0;
static float g_ResizeStartW = 0, g_ResizeStartH = 0;
static float g_ResizeStartTX = 0, g_ResizeStartTY = 0;
static bool g_TouchConsumed = false;

static CSprite2d g_AgentSprite;
static CSprite2d g_MissionSprite;
static bool g_AgentOk = false;
static bool g_MissionOk = false;

static const char* RANK_NAMES[8] = {
    "Junior Agent",
    "Special Agent",
    "Senior Special Agent",
    "Supervisory Special Agent",
    "Assistant Director",
    "Deputy Director",
    "Director",
    "Director General"
};

static const char* SHORT_RANK[8] = {
    "Junior Agent",
    "Special Agent",
    "Senior SA",
    "Supervisory SA",
    "Asst. Director",
    "Deputy Director",
    "Director",
    "Dir. General"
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

static void ClampPanel()
{
    if (g_PW < PANEL_MIN_W) g_PW = PANEL_MIN_W;
    if (g_PW > PANEL_MAX_W) g_PW = PANEL_MAX_W;
    if (g_PH < PANEL_MIN_H) g_PH = PANEL_MIN_H;
    if (g_PH > PANEL_MAX_H) g_PH = PANEL_MAX_H;
    if (g_PX < 4.0f) g_PX = 4.0f;
    if (g_PY < 4.0f) g_PY = 4.0f;
    if (g_PX > 2000.0f) g_PX = 2000.0f;
    if (g_PY > 1200.0f) g_PY = 1200.0f;
}

static void GetTouchFixed(float& outX, float& outY)
{
    float rawX = Input::GetTouchX();
    float rawY = Input::GetTouchY();

    if (rawX <= 700.0f && rawY <= 500.0f)
    {
        outX = rawX;
        outY = rawY;
        return;
    }

    extern int (*ScreenGetWidth)();
    extern int (*ScreenGetHeight)();
    int sw = ScreenGetWidth ? ScreenGetWidth() : 0;
    int sh = ScreenGetHeight ? ScreenGetHeight() : 0;
    if (sw > 0 && sh > 0)
    {
        outX = rawX * (640.0f / (float)sw);
        outY = rawY * (640.0f / (float)sw);
        return;
    }

    outX = rawX;
    outY = rawY;
}

static void DrawFrame()
{
    auto* mv = MV();
    if (!mv) return;
    mv->DrawRect(CVector2D(g_PX - 3, g_PY - 3), CVector2D(g_PW + 6, g_PH + 6), COL_BORDER);
    mv->DrawRect(CVector2D(g_PX, g_PY), CVector2D(g_PW, g_PH), COL_NAVY);
    mv->DrawRect(CVector2D(g_PX, g_PY), CVector2D(g_PW, 3.0f), COL_GOLD);
    mv->DrawRect(CVector2D(g_PX, g_PY + g_PH - 3.0f), CVector2D(g_PW, 3.0f), COL_GOLD_DIM);

    float gx = g_PX + g_PW - 26.0f;
    float gy = g_PY + g_PH - 26.0f;
    mv->DrawRect(CVector2D(gx, gy), CVector2D(22.0f, 22.0f), CRGBA(255, 200, 40, 200));
    mv->DrawString("~y~+", CVector2D(gx + 11.0f, gy + 3.0f), COL_WHITE, ALIGN_CENTER);
}

static void DrawHeader(const char* title, const char* subtitle)
{
    auto* mv = MV();
    if (!mv) return;

    mv->DrawRect(CVector2D(g_PX, g_PY + 3), CVector2D(g_PW, 56.0f), CRGBA(6, 16, 48, 255));

    CSprite2d* logo = Branding::GetLogoSprite();
    if (logo && logo->m_pTexture)
        mv->DrawSprite(logo, CVector2D(g_PX + 10, g_PY + 9), CVector2D(40, 40));
    else
    {
        mv->DrawRect(CVector2D(g_PX + 12, g_PY + 11), CVector2D(36, 36), COL_GOLD);
        mv->DrawString("~y~*", CVector2D(g_PX + 30, g_PY + 18), CRGBA(8, 22, 60, 255), ALIGN_CENTER);
    }

    mv->DrawString(title, CVector2D(g_PX + 58, g_PY + 12), COL_WHITE, ALIGN_LEFT);
    if (subtitle && subtitle[0])
        mv->DrawString(subtitle, CVector2D(g_PX + 58, g_PY + 32), COL_GOLD, ALIGN_LEFT);

    mv->DrawRect(CVector2D(g_PX + 8, g_PY + 60), CVector2D(g_PW - 16, 2.0f), COL_GOLD_DIM);
}

static void DrawMenuItem(float& y, bool alt, const char* title, const char* yellowSub,
                         bool locked, const char* lockRank, std::function<void()> onClick)
{
    auto* mv = MV();
    if (!mv) return;

    const float rx = g_PX + 12;
    const float rw = g_PW - 24;
    const float rh = 56.0f;

    CRGBA bg = locked ? CRGBA(25, 28, 40, 240) : (alt ? COL_NAVY_ROW2 : COL_NAVY_ROW);
    mv->DrawRect(CVector2D(rx, y), CVector2D(rw, rh), bg);
    mv->DrawRect(CVector2D(rx, y), CVector2D(3.0f, rh), locked ? COL_LOCKED : COL_GOLD);

    mv->DrawString(title, CVector2D(rx + 12, y + 8),
                   locked ? COL_LOCKED : COL_WHITE, ALIGN_LEFT);

    if (locked)
    {
        std::string sub = std::string("~y~[LOCK] ") + (lockRank ? lockRank : "higher rank");
        mv->DrawString(sub.c_str(), CVector2D(rx + 12, y + 30), COL_GOLD, ALIGN_LEFT);
    }
    else if (yellowSub && yellowSub[0])
    {
        mv->DrawString(yellowSub, CVector2D(rx + 12, y + 30), COL_GOLD, ALIGN_LEFT);
    }

    if (!locked && onClick)
        AddHit(rx, y, rw, rh, std::move(onClick));

    y += rh + 8.0f;
}

static void DrawButton(float x, float y, float w, float h, const char* label, CRGBA bg, std::function<void()> onClick)
{
    auto* mv = MV();
    if (!mv) return;
    mv->DrawRect(CVector2D(x, y), CVector2D(w, h), bg);
    mv->DrawRect(CVector2D(x, y), CVector2D(w, 2.0f), COL_GOLD_DIM);
    mv->DrawString(label, CVector2D(x + w * 0.5f, y + h * 0.28f), COL_WHITE, ALIGN_CENTER);
    AddHit(x, y, w, h, std::move(onClick));
}

static void DrawTextLine(float x, float y, const char* t, CRGBA c)
{
    if (auto* mv = MV())
        mv->DrawString(t, CVector2D(x, y), c, ALIGN_LEFT);
}

static const char* ShortRequired(SSFeature f)
{
    const char* full = RankAccess::RequiredRankName(f);
    if (!full) return "higher rank";
    for (int i = 0; i < 8; ++i)
    {
        if (strcmp(full, RANK_NAMES[i]) == 0)
            return SHORT_RANK[i];
    }
    return full;
}

static void DrawMain()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~w~U.S. SECRET SERVICE", "~y~PROTECT - SERVE - DEFEND");

    auto* mv = MV();
    if (!mv) return;

    mv->DrawString("~w~CAREER COMMAND", CVector2D(g_PX + 14, g_PY + 68), COL_WHITE, ALIGN_LEFT);
    mv->DrawString("~s~Drag header to move  |  Corner + resize",
                   CVector2D(g_PX + 14, g_PY + 88), COL_MUTED, ALIGN_LEFT);

    float y = g_PY + 112.0f;
    const float btnH = 38.0f;
    const float btnY = g_PY + g_PH - 50.0f;

    if (g_MainPage == 0)
    {
        bool p = RankAccess::Can(SSFeature::AgentProfile);
        DrawMenuItem(y, false, "~w~1. AGENT PROFILE", "~y~Name, rank and ID",
                     !p, ShortRequired(SSFeature::AgentProfile),
                     []() { Menu::OpenProfile(); });

        if (RankAccess::IsAgent())
        {
            bool duty = RankAccess::Can(SSFeature::DutyToggle);
            if (Mod::m_Enabled)
            {
                DrawMenuItem(y, true, "~w~2. GO OFF DUTY", "~y~Stand down from service",
                             !duty, ShortRequired(SSFeature::DutyToggle),
                             []() { Mod::ToggleDuty(false); Menu::ShowNotification("Off duty."); });
            }
            else
            {
                DrawMenuItem(y, true, "~w~2. GO ON DUTY", "~y~Report for duty",
                             !duty, ShortRequired(SSFeature::DutyToggle),
                             []() { Mod::ToggleDuty(true); Menu::ShowNotification("On duty."); });
            }
        }
        else
        {
            DrawMenuItem(y, true, "~w~2. RECRUITMENT", "~y~Join the Service",
                         false, "",
                         []() { Menu::OpenRecruitment(); });
        }

        bool basic = RankAccess::Can(SSFeature::BasicAssignments);
        DrawMenuItem(y, false, "~w~3. SECURITY PATROL", "~y~Junior field jobs",
                     !basic, ShortRequired(SSFeature::BasicAssignments),
                     []() { Menu::OpenAssignment(); });

        DrawButton(g_PX + 14, btnY, 110, btnH, "~w~EXIT", CRGBA(50, 55, 75, 255), []() { Menu::Close(); });
        DrawButton(g_PX + g_PW - 140, btnY, 120, btnH, "~w~NEXT >", COL_BTN_BLUE, []() { g_MainPage = 1; });
    }
    else if (g_MainPage == 1)
    {
        bool a = RankAccess::Can(SSFeature::AvailableAssignments);
        DrawMenuItem(y, false, "~w~4. ASSIGNMENTS", "~y~Available missions",
                     !a, ShortRequired(SSFeature::AvailableAssignments),
                     []() { Menu::OpenAssignment(); });

        bool act = RankAccess::Can(SSFeature::ActiveAssignment);
        DrawMenuItem(y, true, "~w~5. ACTIVE ASSIGNMENT", "~y~Current operation",
                     !act, ShortRequired(SSFeature::ActiveAssignment),
                     []() { Menu::OpenAssignment(); });

        bool vip = RankAccess::Can(SSFeature::VipEscort);
        DrawMenuItem(y, false, "~w~6. VIP PROTECTION", "~y~Escort and motorcade",
                     !vip, ShortRequired(SSFeature::VipEscort),
                     []() { Menu::ShowNotification("VIP Protection — coming soon"); });

        DrawButton(g_PX + 14, btnY, 120, btnH, "~w~< PREV", COL_BTN_BLUE, []() { g_MainPage = 0; });
        DrawButton(g_PX + g_PW - 140, btnY, 120, btnH, "~w~NEXT >", COL_BTN_BLUE, []() { g_MainPage = 2; });
    }
    else
    {
        bool team = RankAccess::Can(SSFeature::SecurityTeam);
        DrawMenuItem(y, false, "~w~7. SECURITY TEAM", "~y~Bodyguards and commands",
                     !team, ShortRequired(SSFeature::SecurityTeam),
                     []() { Menu::ShowNotification("Security Team — coming soon"); });

        bool veh = RankAccess::Can(SSFeature::VehicleManagement);
        DrawMenuItem(y, true, "~w~8. VEHICLES", "~y~Garage and convoy",
                     !veh, ShortRequired(SSFeature::VehicleManagement),
                     []() { Menu::ShowNotification("Vehicle Management — coming soon"); });

        bool radio = RankAccess::Can(SSFeature::RadioDispatch);
        DrawMenuItem(y, false, "~w~9. RADIO DISPATCH", "~y~Alerts and orders",
                     !radio, ShortRequired(SSFeature::RadioDispatch),
                     []() { Menu::OpenRadio(); });

        DrawButton(g_PX + 14, btnY, 120, btnH, "~w~< PREV", COL_BTN_BLUE, []() { g_MainPage = 1; });
        DrawButton(g_PX + g_PW - 130, btnY, 110, btnH, "~w~EXIT", CRGBA(50, 55, 75, 255), []() { Menu::Close(); });
    }
}

static void DrawRecruitment()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~w~RECRUITMENT", "~y~RECRUITMENT CENTER");

    auto* mv = MV();
    if (!mv) return;

    float picX = g_PX + 14, picY = g_PY + 74, picW = 100, picH = 120;
    mv->DrawRect(CVector2D(picX - 2, picY - 2), CVector2D(picW + 4, picH + 4), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(20, 30, 55, 255));
    if (g_AgentOk && g_AgentSprite.m_pTexture)
        mv->DrawSprite(&g_AgentSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~PHOTO", CVector2D(picX + picW * 0.5f, picY + 50), COL_GOLD, ALIGN_CENTER);

    float tx = picX + picW + 12;
    DrawTextLine(tx, g_PY + 78, "~y~JOIN THE SERVICE", COL_GOLD);
    DrawTextLine(tx, g_PY + 102, "~w~Serve your country.", COL_WHITE);
    DrawTextLine(tx, g_PY + 122, "~w~Protect leaders.", COL_WHITE);
    DrawTextLine(tx, g_PY + 150, "~y~Start rank:", COL_GOLD);
    DrawTextLine(tx, g_PY + 170, "~w~Junior Agent", COL_WHITE);

    float by = g_PY + g_PH - 52;
    if (Mod::m_IsAgent)
    {
        DrawTextLine(g_PX + 14, by - 24, "~g~Already an agent.", COL_GREEN);
        DrawButton(g_PX + 14, by, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
    }
    else
    {
        DrawButton(g_PX + 14, by, 140, 36, "~g~APPLY NOW", CRGBA(30, 140, 70, 255), []() {
            if (SecretServiceHQ::IsWaitingForRecruitChoice())
                SecretServiceHQ::AcceptRecruitment();
            else
                Mod::JoinAgency();
            Menu::ShowNotification("Welcome, Junior Agent.");
            Menu::OpenMain();
        });
        DrawButton(g_PX + 170, by, 110, 36, "~w~CANCEL", CRGBA(50, 60, 90, 255), []() {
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

    float picX = g_PX + 14, picY = g_PY + 70, picW = 80, picH = 96;
    mv->DrawRect(CVector2D(picX - 2, picY - 2), CVector2D(picW + 4, picH + 4), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(20, 30, 55, 255));
    if (g_AgentOk && g_AgentSprite.m_pTexture)
        mv->DrawSprite(&g_AgentSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~PHOTO", CVector2D(picX + picW * 0.5f, picY + 38), COL_GOLD, ALIGN_CENTER);

    float tx = picX + picW + 12;
    if (!RankAccess::Can(SSFeature::AgentProfile))
    {
        DrawTextLine(tx, g_PY + 88, "~r~No profile.", COL_RED);
        DrawTextLine(tx, g_PY + 112, "~w~Enlist first.", COL_MUTED);
    }
    else
    {
        DrawTextLine(tx, g_PY + 72, ("~w~Name  ~y~" + AgentProfile::m_AgentName).c_str(), COL_WHITE);
        DrawTextLine(tx, g_PY + 94, ("~w~ID  ~y~USSS-" + std::to_string(1000 + AgentProfile::m_Reputation)).c_str(), COL_WHITE);
        DrawTextLine(tx, g_PY + 116, Mod::m_Enabled ? "~w~Status  ~g~ON DUTY" : "~w~Status  ~w~OFF DUTY", COL_WHITE);
        DrawTextLine(tx, g_PY + 138, ("~w~Rep  ~y~" + std::to_string(AgentProfile::m_Reputation)).c_str(), COL_WHITE);
    }

    float ry = g_PY + 178;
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

    DrawButton(g_PX + 14, g_PY + g_PH - 50, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawAssignment()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~w~ASSIGNMENTS", "~y~OPERATIONS");

    auto* mv = MV();
    if (!mv) return;

    float picX = g_PX + 14, picY = g_PY + 74, picW = g_PW - 28, picH = 80;
    mv->DrawRect(CVector2D(picX - 2, picY - 2), CVector2D(picW + 4, picH + 4), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(20, 30, 55, 255));
    if (g_MissionOk && g_MissionSprite.m_pTexture)
        mv->DrawSprite(&g_MissionSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~MISSION PHOTO", CVector2D(picX + picW * 0.5f, picY + 30), COL_GOLD, ALIGN_CENTER);

    float ty = picY + picH + 12;

    if (!RankAccess::Can(SSFeature::BasicAssignments))
    {
        DrawTextLine(g_PX + 14, ty, "~r~Join as Junior Agent", COL_RED);
    }
    else if (!RankAccess::Can(SSFeature::ActiveAssignment))
    {
        DrawTextLine(g_PX + 14, ty, "~y~Junior unlock:", COL_GOLD);
        DrawTextLine(g_PX + 14, ty + 22, "~w~Security Patrol only", COL_WHITE);
        DrawTextLine(g_PX + 14, ty + 44, "~y~More jobs at Special Agent", COL_GOLD);
    }
    else if (!Mod::m_Enabled)
    {
        DrawTextLine(g_PX + 14, ty, "~w~No active operation.", COL_WHITE);
        DrawTextLine(g_PX + 14, ty + 22, "~y~Go ON DUTY first.", COL_GOLD);
    }
    else
    {
        DrawTextLine(g_PX + 14, ty, "~w~Op: ~y~City Hall Watch", COL_WHITE);
        DrawTextLine(g_PX + 14, ty + 22, "~w~Loc: ~y~LS City Hall", COL_WHITE);
        DrawTextLine(g_PX + 14, ty + 44, "~w~Status: ~g~In Progress", COL_WHITE);
    }

    DrawButton(g_PX + 14, g_PY + g_PH - 52, 100, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawRadio()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~w~RADIO DISPATCH", "~y~COMMUNICATIONS");

    float y = g_PY + 78;
    if (!RankAccess::Can(SSFeature::RadioDispatch))
    {
        DrawTextLine(g_PX + 14, y, "~y~[LOCK] Required:", COL_GOLD);
        DrawTextLine(g_PX + 14, y + 24, ShortRequired(SSFeature::RadioDispatch), COL_WHITE);
    }
    else
    {
        DrawTextLine(g_PX + 14, y, "~g~Channel open.", COL_GREEN);
        DrawTextLine(g_PX + 14, y + 28, "~w~Dispatch online.", COL_WHITE);
        DrawButton(g_PX + 14, y + 70, 160, 36, "~w~ACKNOWLEDGE", COL_BTN_BLUE, []() {
            Menu::ShowNotification("Copy that, Dispatch.");
        });
    }

    DrawButton(g_PX + 14, g_PY + g_PH - 52, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawDept()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~w~DEPARTMENT SERVICES", "~y~SUPPORT");

    float y = g_PY + 76;
    if (!RankAccess::Can(SSFeature::VehicleManagement))
    {
        DrawTextLine(g_PX + 14, y, "~y~[LOCK] Required:", COL_GOLD);
        DrawTextLine(g_PX + 14, y + 24, ShortRequired(SSFeature::VehicleManagement), COL_WHITE);
    }
    else
    {
        DrawMenuItem(y, false, "~w~Security Briefings", "~y~Latest updates",
                     false, "", []() { Menu::ShowNotification("Briefings — soon"); });
        DrawMenuItem(y, true, "~w~Equipment", "~y~Authorized gear",
                     false, "", []() { Menu::ShowNotification("Equipment — soon"); });
    }

    DrawButton(g_PX + 14, g_PY + g_PH - 52, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawAgentCmds()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~w~AGENT COMMANDS", "~y~DUTY AND OPTIONS");

    float y = g_PY + 78;
    if (!RankAccess::Can(SSFeature::DutyToggle))
    {
        DrawTextLine(g_PX + 14, y, "~r~Not an agent yet.", COL_RED);
    }
    else
    {
        if (Mod::m_Enabled)
            DrawMenuItem(y, false, "~w~GO OFF DUTY", "~y~Stand down",
                         false, "", []() { Mod::ToggleDuty(false); });
        else
            DrawMenuItem(y, false, "~w~GO ON DUTY", "~y~Report for duty",
                         false, "", []() { Mod::ToggleDuty(true); });

        DrawMenuItem(y, true, "~w~OPEN PROFILE", "~y~Career file",
                     false, "", []() { Menu::OpenProfile(); });

        DrawMenuItem(y, false, "~w~ABOUT", "~y~Mod credits",
                     false, "", []() { Mod::ShowCredits(); });
    }

    DrawButton(g_PX + 14, g_PY + g_PH - 52, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

void CustomUI::Init()
{
    g_ExtraTried = false;
    g_ExtraTexDelay = 2500;
    g_AgentOk = false;
    g_MissionOk = false;
    g_MainPage = 0;
    g_PanelDragging = false;
    g_PanelResizing = false;
    Log::Info("CustomUI::Init — fixed layout, short ranks, reliable drag/resize");
}

static void* LoadTexSafe(IMenuVSL* mv, const std::string& path, const char* name)
{
    struct stat st;
    if (stat(path.c_str(), &st) != 0) return nullptr;
    if (st.st_size > 400 * 1024) return nullptr;
    try { return mv->LoadRwTextureFromFile(path, name, false); }
    catch (...) { return nullptr; }
}

void CustomUI::TryLoadExtraTextures()
{
    if (g_ExtraTried) return;
    auto* mv = MV();
    if (!mv) return;
    g_ExtraTried = true;

    std::string base = SSConfig::GetConfigFolder() + "/assets/";
    if (void* t = LoadTexSafe(mv, base + "agent.png", "ss_agent"))
    {
        g_AgentSprite.m_pTexture = reinterpret_cast<RwTexture*>(t);
        g_AgentOk = true;
    }
    if (void* t = LoadTexSafe(mv, base + "mission.png", "ss_mission"))
    {
        g_MissionSprite.m_pTexture = reinterpret_cast<RwTexture*>(t);
        g_MissionOk = true;
    }
}

void CustomUI::Update(int dt)
{
    if (!Menu::m_Visible) return;
    if (!MV()) return;

    extern bool* userPaused;
    extern bool* codePaused;
    if ((userPaused && *userPaused) || (codePaused && *codePaused))
        return;

    if (!g_ExtraTried)
    {
        g_ExtraTexDelay -= dt;
        if (g_ExtraTexDelay <= 0)
            TryLoadExtraTextures();
    }

    float tx, ty;
    GetTouchFixed(tx, ty);
    bool down = Input::IsTouchDown();

    bool inHeader = PointIn(tx, ty, g_PX, g_PY, g_PW, 60.0f);
    bool inGrip = PointIn(tx, ty, g_PX + g_PW - 36.0f, g_PY + g_PH - 36.0f, 36.0f, 36.0f);

    if (down && !g_Pressing)
    {
        g_Pressing = true;
        g_PressX = tx;
        g_PressY = ty;
        g_TouchConsumed = false;

        if (inGrip)
        {
            g_PanelResizing = true;
            g_ResizeStartW = g_PW;
            g_ResizeStartH = g_PH;
            g_ResizeStartTX = tx;
            g_ResizeStartTY = ty;
            g_TouchConsumed = true;
        }
        else if (inHeader)
        {
            g_PanelDragging = true;
            g_PanelDragOffX = tx - g_PX;
            g_PanelDragOffY = ty - g_PY;
            g_TouchConsumed = true;
        }
    }

    if (down && g_Pressing)
    {
        if (g_PanelResizing)
        {
            g_PW = g_ResizeStartW + (tx - g_ResizeStartTX);
            g_PH = g_ResizeStartH + (ty - g_ResizeStartTY);
            ClampPanel();
            g_TouchConsumed = true;
        }
        else if (g_PanelDragging)
        {
            g_PX = tx - g_PanelDragOffX;
            g_PY = ty - g_PanelDragOffY;
            ClampPanel();
            g_TouchConsumed = true;
        }
    }

    if (!down && g_Pressing)
    {
        bool wasDragOrResize = g_PanelDragging || g_PanelResizing;
        g_PanelDragging = false;
        g_PanelResizing = false;
        g_Pressing = false;

        if (!wasDragOrResize)
        {
            float dx = tx - g_PressX;
            float dy = ty - g_PressY;
            if (dx * dx + dy * dy < 36 * 36)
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
    auto* mv = MV();
    if (!mv) return;

    extern bool* userPaused;
    extern bool* codePaused;
    if ((userPaused && *userPaused) || (codePaused && *codePaused))
        return;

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
