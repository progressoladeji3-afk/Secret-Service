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

static float g_PX = 280.0f;
static float g_PY = 20.0f;
static float g_PW = 640.0f;
static float g_PH = 560.0f;

static const float PANEL_MIN_W = 420.0f;
static const float PANEL_MAX_W = 780.0f;
static const float PANEL_MIN_H = 420.0f;
static const float PANEL_MAX_H = 700.0f;

static const CRGBA COL_NAVY(6, 14, 42, 250);
static const CRGBA COL_NAVY_ROW(12, 28, 72, 245);
static const CRGBA COL_NAVY_ROW2(18, 38, 90, 245);
static const CRGBA COL_GOLD(255, 200, 40, 255);
static const CRGBA COL_GOLD_DIM(210, 170, 40, 255);
static const CRGBA COL_WHITE(255, 255, 255, 255);
static const CRGBA COL_MUTED(170, 185, 210, 255);
static const CRGBA COL_GREEN(60, 200, 100, 255);
static const CRGBA COL_RED(210, 70, 70, 255);
static const CRGBA COL_BTN_BLUE(30, 80, 170, 255);
static const CRGBA COL_BTN_GREEN(25, 130, 65, 255);
static const CRGBA COL_BORDER(255, 200, 40, 255);
static const CRGBA COL_LOCKED(110, 115, 130, 255);
static const CRGBA COL_GREY_RANK(100, 105, 120, 255);
static const CRGBA COL_HEADER(4, 10, 32, 255);

struct HitBtn { float x, y, w, h; std::function<void()> onClick; };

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
    "Junior Agent", "Special Agent", "Senior Special Agent", "Supervisory Special Agent",
    "Assistant Director", "Deputy Director", "Director", "Director General"
};
static const char* SHORT_RANK[8] = {
    "Junior Agent", "Special Agent", "Senior SA", "Supervisory SA",
    "Asst. Director", "Deputy Director", "Director", "Dir. General"
};

static IMenuVSL* MV() { return reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL()); }
static void ClearHits() { g_Hits.clear(); }
static void AddHit(float x, float y, float w, float h, std::function<void()> fn) {
    g_Hits.push_back({ x, y, w, h, std::move(fn) });
}
static bool PointIn(float px, float py, float x, float y, float w, float h) {
    return px >= x && px <= x + w && py >= y && py <= y + h;
}
static void ClampPanel() {
    if (g_PW < PANEL_MIN_W) g_PW = PANEL_MIN_W;
    if (g_PW > PANEL_MAX_W) g_PW = PANEL_MAX_W;
    if (g_PH < PANEL_MIN_H) g_PH = PANEL_MIN_H;
    if (g_PH > PANEL_MAX_H) g_PH = PANEL_MAX_H;
    if (g_PX < 4.0f) g_PX = 4.0f;
    if (g_PY < 4.0f) g_PY = 4.0f;
    if (g_PX > 2000.0f) g_PX = 2000.0f;
    if (g_PY > 1200.0f) g_PY = 1200.0f;
}
static void GetTouchFixed(float& outX, float& outY) {
    float rawX = Input::GetTouchX();
    float rawY = Input::GetTouchY();
    if (rawX <= 800.0f && rawY <= 600.0f) { outX = rawX; outY = rawY; return; }
    extern int (*ScreenGetWidth)();
    int sw = ScreenGetWidth ? ScreenGetWidth() : 0;
    if (sw > 0) { outX = rawX * (640.0f / (float)sw); outY = rawY * (640.0f / (float)sw); return; }
    outX = rawX; outY = rawY;
}

static void DrawFrame() {
    auto* mv = MV(); if (!mv) return;
    mv->DrawRect(CVector2D(g_PX - 4, g_PY - 4), CVector2D(g_PW + 8, g_PH + 8), COL_BORDER);
    mv->DrawRect(CVector2D(g_PX, g_PY), CVector2D(g_PW, g_PH), COL_NAVY);
    mv->DrawRect(CVector2D(g_PX, g_PY), CVector2D(g_PW, 4.0f), COL_GOLD);
    mv->DrawRect(CVector2D(g_PX, g_PY + g_PH - 4.0f), CVector2D(g_PW, 4.0f), COL_GOLD_DIM);
    float gx = g_PX + g_PW - 28.0f, gy = g_PY + g_PH - 28.0f;
    mv->DrawRect(CVector2D(gx, gy), CVector2D(24.0f, 24.0f), CRGBA(255, 200, 40, 200));
    mv->DrawString("~y~+", CVector2D(gx + 12.0f, gy + 4.0f), COL_WHITE, ALIGN_CENTER);
}

static void DrawHeader(const char* title, const char* subtitle) {
    auto* mv = MV(); if (!mv) return;
    mv->DrawRect(CVector2D(g_PX, g_PY + 4), CVector2D(g_PW, 64.0f), COL_HEADER);
    CSprite2d* logo = Branding::GetLogoSprite();
    if (logo && logo->m_pTexture)
        mv->DrawSprite(logo, CVector2D(g_PX + 12, g_PY + 10), CVector2D(48, 48));
    else {
        mv->DrawRect(CVector2D(g_PX + 14, g_PY + 12), CVector2D(44, 44), COL_GOLD);
        mv->DrawString("~y~*", CVector2D(g_PX + 36, g_PY + 22), CRGBA(8, 22, 60, 255), ALIGN_CENTER);
    }
    mv->DrawString(title, CVector2D(g_PX + 70, g_PY + 14), COL_WHITE, ALIGN_LEFT);
    if (subtitle && subtitle[0])
        mv->DrawString(subtitle, CVector2D(g_PX + 70, g_PY + 38), COL_GOLD, ALIGN_LEFT);
    mv->DrawRect(CVector2D(g_PX + 10, g_PY + 70), CVector2D(g_PW - 20, 2.5f), COL_GOLD);
}

static void DrawRow(float& y, bool alt, const char* leftTitle, const char* rightDesc,
                    bool locked, const char* lockRank, std::function<void()> onClick) {
    auto* mv = MV(); if (!mv) return;
    const float rx = g_PX + 12, rw = g_PW - 24, rh = 52.0f;
    CRGBA bg = locked ? CRGBA(22, 26, 40, 245) : (alt ? COL_NAVY_ROW2 : COL_NAVY_ROW);
    mv->DrawRect(CVector2D(rx, y), CVector2D(rw, rh), bg);
    mv->DrawRect(CVector2D(rx, y), CVector2D(4.0f, rh), locked ? COL_LOCKED : COL_GOLD);
    float midX = rx + rw * 0.42f;
    mv->DrawString(leftTitle, CVector2D(rx + 14, y + 16), locked ? COL_LOCKED : COL_WHITE, ALIGN_LEFT);
    if (locked) {
        std::string sub = std::string("~y~[LOCK] ") + (lockRank ? lockRank : "higher rank");
        mv->DrawString(sub.c_str(), CVector2D(midX, y + 16), COL_GOLD, ALIGN_LEFT);
    } else if (rightDesc && rightDesc[0]) {
        mv->DrawString(rightDesc, CVector2D(midX, y + 16), COL_MUTED, ALIGN_LEFT);
    }
    if (!locked && onClick) AddHit(rx, y, rw, rh, std::move(onClick));
    y += rh + 5.0f;
}

static void DrawButton(float x, float y, float w, float h, const char* label, CRGBA bg, std::function<void()> onClick) {
    auto* mv = MV(); if (!mv) return;
    mv->DrawRect(CVector2D(x, y), CVector2D(w, h), bg);
    mv->DrawRect(CVector2D(x, y), CVector2D(w, 2.5f), COL_GOLD_DIM);
    mv->DrawString(label, CVector2D(x + w * 0.5f, y + h * 0.28f), COL_WHITE, ALIGN_CENTER);
    AddHit(x, y, w, h, std::move(onClick));
}

static void DrawTextLine(float x, float y, const char* t, CRGBA c) {
    if (auto* mv = MV()) mv->DrawString(t, CVector2D(x, y), c, ALIGN_LEFT);
}

static const char* ShortRequired(SSFeature f) {
    const char* full = RankAccess::RequiredRankName(f);
    if (!full) return "higher rank";
    for (int i = 0; i < 8; ++i)
        if (strcmp(full, RANK_NAMES[i]) == 0) return SHORT_RANK[i];
    return full;
}

static void DrawMain() {
    ClearHits(); DrawFrame();
    DrawHeader("~w~U.S. SECRET SERVICE", "~y~PROTECT  ·  SERVE  ·  DEFEND");
    auto* mv = MV(); if (!mv) return;
    mv->DrawRect(CVector2D(g_PX + 12, g_PY + 78), CVector2D(g_PW - 24, 28.0f), CRGBA(255, 200, 40, 220));
    mv->DrawString("~b~CAREER COMMAND", CVector2D(g_PX + g_PW * 0.5f, g_PY + 82), CRGBA(8, 22, 60, 255), ALIGN_CENTER);
    float y = g_PY + 116.0f;
    const float btnH = 40.0f, btnY = g_PY + g_PH - 54.0f;
    if (g_MainPage == 0) {
        bool p = RankAccess::Can(SSFeature::AgentProfile);
        DrawRow(y, false, "~w~1. VIEW PROFILE", "~s~Check your career details and rank.", !p, ShortRequired(SSFeature::AgentProfile), []() { Menu::OpenProfile(); });
        if (RankAccess::IsAgent()) {
            bool duty = RankAccess::Can(SSFeature::DutyToggle);
            if (Mod::m_Enabled)
                DrawRow(y, true, "~w~2. GO OFF DUTY", "~s~Stand down from active service.", !duty, ShortRequired(SSFeature::DutyToggle), []() { Mod::ToggleDuty(false); Menu::ShowNotification("Off duty."); });
            else
                DrawRow(y, true, "~w~2. GO ON DUTY", "~s~Report for duty and begin operations.", !duty, ShortRequired(SSFeature::DutyToggle), []() { Mod::ToggleDuty(true); Menu::ShowNotification("On duty."); });
        } else {
            DrawRow(y, true, "~w~2. RECRUITMENT", "~s~Join the U.S. Secret Service.", false, "", []() { Menu::OpenRecruitment(); });
        }
        bool basic = RankAccess::Can(SSFeature::BasicAssignments);
        DrawRow(y, false, "~w~3. SECURITY PATROL", "~s~Junior field jobs and local patrols.", !basic, ShortRequired(SSFeature::BasicAssignments), []() { Menu::OpenAssignment(); });
        DrawButton(g_PX + 16, btnY, 130, btnH, "~w~X  EXIT", CRGBA(50, 55, 75, 255), []() { Menu::Close(); });
        DrawButton(g_PX + g_PW - 160, btnY, 140, btnH, "~w~A  SELECT", COL_BTN_BLUE, []() { g_MainPage = 1; });
    } else if (g_MainPage == 1) {
        bool a = RankAccess::Can(SSFeature::AvailableAssignments);
        DrawRow(y, false, "~w~4. ASSIGNMENTS", "~s~Available missions and operations.", !a, ShortRequired(SSFeature::AvailableAssignments), []() { Menu::OpenAssignment(); });
        bool act = RankAccess::Can(SSFeature::ActiveAssignment);
        DrawRow(y, true, "~w~5. ACTIVE ASSIGNMENT", "~s~View your current mission or operation.", !act, ShortRequired(SSFeature::ActiveAssignment), []() { Menu::OpenAssignment(); });
        bool vip = RankAccess::Can(SSFeature::VipEscort);
        DrawRow(y, false, "~w~6. VIP PROTECTION", "~s~Escort and motorcade security.", !vip, ShortRequired(SSFeature::VipEscort), []() { Menu::ShowNotification("VIP Protection — coming soon"); });
        DrawButton(g_PX + 16, btnY, 140, btnH, "~w~<  PREV", COL_BTN_BLUE, []() { g_MainPage = 0; });
        DrawButton(g_PX + g_PW - 160, btnY, 140, btnH, "~w~NEXT  >", COL_BTN_BLUE, []() { g_MainPage = 2; });
    } else {
        bool team = RankAccess::Can(SSFeature::SecurityTeam);
        DrawRow(y, false, "~w~7. SECURITY TEAM", "~s~Bodyguards and field commands.", !team, ShortRequired(SSFeature::SecurityTeam), []() { Menu::ShowNotification("Security Team — coming soon"); });
        bool veh = RankAccess::Can(SSFeature::VehicleManagement);
        DrawRow(y, true, "~w~8. DEPARTMENT SERVICES", "~s~Support tools, gear and transport.", !veh, ShortRequired(SSFeature::VehicleManagement), []() { Menu::OpenDeptServices(); });
        bool radio = RankAccess::Can(SSFeature::RadioDispatch);
        DrawRow(y, false, "~w~9. RADIO & DISPATCH", "~s~Listen to alerts and respond.", !radio, ShortRequired(SSFeature::RadioDispatch), []() { Menu::OpenRadio(); });
        DrawButton(g_PX + 16, btnY, 140, btnH, "~w~<  PREV", COL_BTN_BLUE, []() { g_MainPage = 1; });
        DrawButton(g_PX + g_PW - 150, btnY, 130, btnH, "~w~X  EXIT", CRGBA(50, 55, 75, 255), []() { Menu::Close(); });
    }
}

static void DrawRecruitment() {
    ClearHits(); DrawFrame();
    DrawHeader("~w~U.S. SECRET SERVICE", "~y~RECRUITMENT CENTER");
    auto* mv = MV(); if (!mv) return;
    float picX = g_PX + 16, picY = g_PY + 86, picW = 200.0f, picH = 280.0f;
    mv->DrawRect(CVector2D(picX - 3, picY - 3), CVector2D(picW + 6, picH + 6), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(16, 24, 48, 255));
    if (g_AgentOk && g_AgentSprite.m_pTexture)
        mv->DrawSprite(&g_AgentSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~AGENT PHOTO", CVector2D(picX + picW * 0.5f, picY + picH * 0.45f), COL_GOLD, ALIGN_CENTER);
    float tx = picX + picW + 18;
    DrawTextLine(tx, g_PY + 92, "~y~JOIN THE U.S. SECRET SERVICE", COL_GOLD);
    DrawTextLine(tx, g_PY + 122, "~w~Serve your country, protect national", COL_WHITE);
    DrawTextLine(tx, g_PY + 142, "~w~leaders and uphold the highest", COL_WHITE);
    DrawTextLine(tx, g_PY + 162, "~w~standards of security and integrity.", COL_WHITE);
    DrawTextLine(tx, g_PY + 200, "~y~Requirements:", COL_GOLD);
    DrawTextLine(tx, g_PY + 226, "~w~• Minimum Age: 18+ Years", COL_MUTED);
    DrawTextLine(tx, g_PY + 248, "~w~• Good Conduct Record", COL_MUTED);
    DrawTextLine(tx, g_PY + 270, "~w~• Security Clearance", COL_MUTED);
    DrawTextLine(tx, g_PY + 300, "~y~Start Rank:  ~w~Junior Agent", COL_WHITE);
    float by = g_PY + g_PH - 58;
    if (Mod::m_IsAgent) {
        DrawTextLine(tx, by - 28, "~g~Already an agent.", COL_GREEN);
        DrawButton(g_PX + 16, by, 140, 40, "~w~B  BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
    } else {
        DrawButton(g_PX + 16, by, 160, 40, "~w~APPLY NOW", COL_BTN_GREEN, []() {
            if (SecretServiceHQ::IsWaitingForRecruitChoice()) SecretServiceHQ::AcceptRecruitment();
            else Mod::JoinAgency();
            Menu::ShowNotification("Welcome, Junior Agent."); Menu::OpenMain();
        });
        DrawButton(g_PX + 190, by, 130, 40, "~w~CANCEL", CRGBA(50, 60, 90, 255), []() {
            if (SecretServiceHQ::IsWaitingForRecruitChoice()) { SecretServiceHQ::DeclineRecruitment(); Menu::Close(); }
            else Menu::OpenMain();
        });
    }
}

static void DrawProfile() {
    ClearHits(); DrawFrame();
    DrawHeader("~w~CAREER PROFILE", "~y~AGENT INFORMATION");
    auto* mv = MV(); if (!mv) return;
    float picX = g_PX + 16, picY = g_PY + 86, picW = 180.0f, picH = 220.0f;
    mv->DrawRect(CVector2D(picX - 3, picY - 3), CVector2D(picW + 6, picH + 6), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(16, 24, 48, 255));
    if (g_AgentOk && g_AgentSprite.m_pTexture)
        mv->DrawSprite(&g_AgentSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~PHOTO", CVector2D(picX + picW * 0.5f, picY + picH * 0.42f), COL_GOLD, ALIGN_CENTER);
    float tx = picX + picW + 20;
    if (!RankAccess::Can(SSFeature::AgentProfile)) {
        DrawTextLine(tx, g_PY + 120, "~r~No profile yet.", COL_RED);
        DrawTextLine(tx, g_PY + 148, "~w~Enlist first at Recruitment.", COL_MUTED);
    } else {
        DrawTextLine(tx, g_PY + 95, ("~w~Name:       ~y~" + AgentProfile::m_AgentName).c_str(), COL_WHITE);
        DrawTextLine(tx, g_PY + 122, ("~w~Rank:       ~y~" + std::string(RANK_NAMES[std::max(0, RankAccess::RankIndex())])).c_str(), COL_WHITE);
        DrawTextLine(tx, g_PY + 149, ("~w~ID:         ~y~USSS-" + std::to_string(1000 + AgentProfile::m_Reputation)).c_str(), COL_WHITE);
        DrawTextLine(tx, g_PY + 176, "~w~Department: ~y~Presidential Security", COL_WHITE);
        DrawTextLine(tx, g_PY + 203, Mod::m_Enabled ? "~w~Status:     ~g~Active / ON DUTY" : "~w~Status:     ~w~OFF DUTY", COL_WHITE);
        DrawTextLine(tx, g_PY + 230, ("~w~Reputation: ~y~" + std::to_string(AgentProfile::m_Reputation)).c_str(), COL_WHITE);
    }
    DrawTextLine(g_PX + 16, g_PY + g_PH - 95, "~s~Integrity. Vigilance. Excellence.", COL_MUTED);
    DrawButton(g_PX + 16, g_PY + g_PH - 56, 140, 40, "~w~B  BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawAssignment() {
    ClearHits(); DrawFrame();
    DrawHeader("~w~ACTIVE ASSIGNMENT", "~y~CURRENT OPERATION");
    auto* mv = MV(); if (!mv) return;
    float picX = g_PX + 16, picY = g_PY + 86, picW = g_PW - 32, picH = 160.0f;
    mv->DrawRect(CVector2D(picX - 3, picY - 3), CVector2D(picW + 6, picH + 6), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(16, 24, 48, 255));
    if (g_MissionOk && g_MissionSprite.m_pTexture)
        mv->DrawSprite(&g_MissionSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~MISSION PHOTO", CVector2D(picX + picW * 0.5f, picY + 65), COL_GOLD, ALIGN_CENTER);
    float ty = picY + picH + 18;
    if (!RankAccess::Can(SSFeature::BasicAssignments))
        DrawTextLine(g_PX + 18, ty, "~r~Join as Junior Agent to unlock patrols.", COL_RED);
    else if (!RankAccess::Can(SSFeature::ActiveAssignment)) {
        DrawTextLine(g_PX + 18, ty, "~y~Junior unlock: Security Patrol only", COL_GOLD);
        DrawTextLine(g_PX + 18, ty + 26, "~w~More operations unlock at Special Agent.", COL_WHITE);
    } else if (!Mod::m_Enabled) {
        DrawTextLine(g_PX + 18, ty, "~w~No active operation.", COL_WHITE);
        DrawTextLine(g_PX + 18, ty + 26, "~y~Go ON DUTY first from Career Command.", COL_GOLD);
    } else {
        DrawTextLine(g_PX + 18, ty, "~w~Operation:  ~y~City Hall Watch", COL_WHITE);
        DrawTextLine(g_PX + 18, ty + 26, "~w~Location:   ~y~LS City Hall", COL_WHITE);
        DrawTextLine(g_PX + 18, ty + 52, "~w~Objective:  ~y~Secure the perimeter", COL_WHITE);
        DrawTextLine(g_PX + 18, ty + 78, "~w~Status:     ~g~In Progress", COL_WHITE);
    }
    DrawButton(g_PX + 16, g_PY + g_PH - 56, 140, 40, "~w~B  BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawRadio() {
    ClearHits(); DrawFrame();
    DrawHeader("~w~RADIO & DISPATCH", "~y~COMMUNICATIONS");
    float y = g_PY + 90;
    if (!RankAccess::Can(SSFeature::RadioDispatch)) {
        DrawTextLine(g_PX + 18, y, "~y~[LOCK] Required:", COL_GOLD);
        DrawTextLine(g_PX + 18, y + 28, ShortRequired(SSFeature::RadioDispatch), COL_WHITE);
    } else {
        DrawTextLine(g_PX + 18, y, "~g~Channel open.", COL_GREEN);
        DrawTextLine(g_PX + 18, y + 30, "~w~Dispatch online. Awaiting orders.", COL_WHITE);
        DrawButton(g_PX + 18, y + 80, 180, 40, "~w~ACKNOWLEDGE", COL_BTN_BLUE, []() { Menu::ShowNotification("Copy that, Dispatch."); });
    }
    DrawButton(g_PX + 16, g_PY + g_PH - 56, 140, 40, "~w~B  BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawDept() {
    ClearHits(); DrawFrame();
    DrawHeader("~w~DEPARTMENT SERVICES", "~y~SERVICES & SUPPORT");
    float y = g_PY + 90;
    if (!RankAccess::Can(SSFeature::VehicleManagement)) {
        DrawTextLine(g_PX + 18, y, "~y~[LOCK] Required:", COL_GOLD);
        DrawTextLine(g_PX + 18, y + 28, ShortRequired(SSFeature::VehicleManagement), COL_WHITE);
    } else {
        DrawRow(y, false, "~w~Security Briefings", "~s~Get latest security updates.", false, "", []() { Menu::ShowNotification("Briefings — soon"); });
        DrawRow(y, true, "~w~Training Programs", "~s~Improve your field skills.", false, "", []() { Menu::ShowNotification("Training — soon"); });
        DrawRow(y, false, "~w~Equipment Access", "~s~Obtain authorized gear.", false, "", []() { Menu::ShowNotification("Equipment — soon"); });
        DrawRow(y, true, "~w~Special Transport", "~s~Request official vehicles.", false, "", []() { Menu::ShowNotification("Transport — soon"); });
        DrawRow(y, false, "~w~Emergency Support", "~s~Get immediate assistance.", false, "", []() { Menu::ShowNotification("Emergency — soon"); });
    }
    DrawButton(g_PX + 16, g_PY + g_PH - 56, 140, 40, "~w~B  BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawAgentCmds() {
    ClearHits(); DrawFrame();
    DrawHeader("~w~AGENT COMMANDS", "~y~DUTY AND OPTIONS");
    float y = g_PY + 90;
    if (!RankAccess::Can(SSFeature::DutyToggle))
        DrawTextLine(g_PX + 18, y, "~r~Not an agent yet.", COL_RED);
    else {
        if (Mod::m_Enabled)
            DrawRow(y, false, "~w~GO OFF DUTY", "~s~Stand down from service.", false, "", []() { Mod::ToggleDuty(false); });
        else
            DrawRow(y, false, "~w~GO ON DUTY", "~s~Report for duty.", false, "", []() { Mod::ToggleDuty(true); });
        DrawRow(y, true, "~w~OPEN PROFILE", "~s~View career file and ranks.", false, "", []() { Menu::OpenProfile(); });
        DrawRow(y, false, "~w~ABOUT", "~s~Mod credits and version.", false, "", []() { Mod::ShowCredits(); });
    }
    DrawButton(g_PX + 16, g_PY + g_PH - 56, 140, 40, "~w~B  BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

void CustomUI::Init() {
    g_ExtraTried = false; g_ExtraTexDelay = 2500; g_AgentOk = false; g_MissionOk = false;
    g_MainPage = 0; g_PanelDragging = false; g_PanelResizing = false;
    Log::Info("CustomUI::Init — mockup layout (big photos, two-column rows)");
}

static void* LoadTexSafe(IMenuVSL* mv, const std::string& path, const char* name) {
    struct stat st;
    if (stat(path.c_str(), &st) != 0) return nullptr;
    if (st.st_size > 400 * 1024) return nullptr;
    try { return mv->LoadRwTextureFromFile(path, name, false); } catch (...) { return nullptr; }
}

void CustomUI::TryLoadExtraTextures() {
    if (g_ExtraTried) return;
    auto* mv = MV(); if (!mv) return;
    g_ExtraTried = true;
    std::string base = SSConfig::GetConfigFolder() + "/assets/";
    if (void* t = LoadTexSafe(mv, base + "agent.png", "ss_agent")) {
        g_AgentSprite.m_pTexture = reinterpret_cast<RwTexture*>(t); g_AgentOk = true;
    }
    if (void* t = LoadTexSafe(mv, base + "mission.png", "ss_mission")) {
        g_MissionSprite.m_pTexture = reinterpret_cast<RwTexture*>(t); g_MissionOk = true;
    }
}

void CustomUI::Update(int dt) {
    if (!Menu::m_Visible) return; if (!MV()) return;
    extern bool* userPaused; extern bool* codePaused;
    if ((userPaused && *userPaused) || (codePaused && *codePaused)) return;
    if (!g_ExtraTried) { g_ExtraTexDelay -= dt; if (g_ExtraTexDelay <= 0) TryLoadExtraTextures(); }
    float tx, ty; GetTouchFixed(tx, ty); bool down = Input::IsTouchDown();
    bool inHeader = PointIn(tx, ty, g_PX, g_PY, g_PW, 68.0f);
    bool inGrip = PointIn(tx, ty, g_PX + g_PW - 40.0f, g_PY + g_PH - 40.0f, 40.0f, 40.0f);
    if (down && !g_Pressing) {
        g_Pressing = true; g_PressX = tx; g_PressY = ty; g_TouchConsumed = false;
        if (inGrip) { g_PanelResizing = true; g_ResizeStartW = g_PW; g_ResizeStartH = g_PH; g_ResizeStartTX = tx; g_ResizeStartTY = ty; g_TouchConsumed = true; }
        else if (inHeader) { g_PanelDragging = true; g_PanelDragOffX = tx - g_PX; g_PanelDragOffY = ty - g_PY; g_TouchConsumed = true; }
    }
    if (down && g_Pressing) {
        if (g_PanelResizing) { g_PW = g_ResizeStartW + (tx - g_ResizeStartTX); g_PH = g_ResizeStartH + (ty - g_ResizeStartTY); ClampPanel(); g_TouchConsumed = true; }
        else if (g_PanelDragging) { g_PX = tx - g_PanelDragOffX; g_PY = ty - g_PanelDragOffY; ClampPanel(); g_TouchConsumed = true; }
    }
    if (!down && g_Pressing) {
        bool wasDragOrResize = g_PanelDragging || g_PanelResizing;
        g_PanelDragging = false; g_PanelResizing = false; g_Pressing = false;
        if (!wasDragOrResize) {
            float dx = tx - g_PressX, dy = ty - g_PressY;
            if (dx * dx + dy * dy < 36 * 36) {
                for (auto it = g_Hits.rbegin(); it != g_Hits.rend(); ++it)
                    if (PointIn(tx, ty, it->x, it->y, it->w, it->h)) { if (it->onClick) it->onClick(); break; }
            }
        }
    }
}

void CustomUI::Draw() {
    if (!Menu::m_Visible) return;
    auto* mv = MV(); if (!mv) return;
    extern bool* userPaused; extern bool* codePaused;
    if ((userPaused && *userPaused) || (codePaused && *codePaused)) return;
    mv->SetDrawWithFixedScale(true);
    switch (Menu::m_State) {
    case MenuState::Main: DrawMain(); break;
    case MenuState::Recruitment: DrawRecruitment(); break;
    case MenuState::Profile: DrawProfile(); break;
    case MenuState::Assignment: DrawAssignment(); break;
    case MenuState::Radio: DrawRadio(); break;
    case MenuState::DeptServices: DrawDept(); break;
    case MenuState::AgentCommands: DrawAgentCmds(); break;
    default: break;
    }
}
