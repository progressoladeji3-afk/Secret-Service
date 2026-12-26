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
#include "menuvsl/IScreenButton.h"

#include <string>
#include <vector>
#include <functional>
#include <sys/stat.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>

struct RwTexture;

static float g_PX = 280.0f;
static float g_PY = 20.0f;
static float g_PW = 520.0f;
static float g_PH = 500.0f;

static const float PANEL_MIN_W = 400.0f;
static const float PANEL_MAX_W = 700.0f;
static const float PANEL_MIN_H = 400.0f;
static const float PANEL_MAX_H = 650.0f;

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
static int g_DownMs = 0;
static bool g_Classified = false;
// The game can report the previous touch position for the first frame of a
// new touch, so wait this long before deciding what the finger landed on.
static const int TOUCH_SETTLE_MS = 40;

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

static const float GTA_W = 1080.0f;
static const float GTA_H = 580.0f;

static void GetScreenSize(int& sw, int& sh) {
    extern int (*ScreenGetWidth)();
    extern int (*ScreenGetHeight)();
    sw = ScreenGetWidth ? ScreenGetWidth() : 0;
    sh = ScreenGetHeight ? ScreenGetHeight() : 0;
}

static void FixedToScreen(float& x, float& y) {
    int sw, sh; GetScreenSize(sw, sh);
    if (sw > 0 && sh > 0) {
        x = x * ((float)sw / GTA_W);
        y = y * ((float)sh / GTA_H);
    }
}

static void ScreenToFixed(float& x, float& y) {
    int sw, sh; GetScreenSize(sw, sh);
    if (sw > 0 && sh > 0) {
        x = x * (GTA_W / (float)sw);
        y = y * (GTA_H / (float)sh);
    }
}

static bool TouchInFixedRect(float rawX, float rawY, float fx, float fy, float fw, float fh, float pad = 12.0f) {
    float x1 = fx, y1 = fy, x2 = fx + fw, y2 = fy + fh;
    FixedToScreen(x1, y1);
    FixedToScreen(x2, y2);
    if (x2 < x1) { float t = x1; x1 = x2; x2 = t; }
    if (y2 < y1) { float t = y1; y1 = y2; y2 = t; }
    return rawX >= (x1 - pad) && rawX <= (x2 + pad) && rawY >= (y1 - pad) && rawY <= (y2 + pad);
}

static void GetTouchRaw(float& outX, float& outY) {
    outX = Input::GetTouchX();
    outY = Input::GetTouchY();
}

// Button presses are detected by MenuVSL: an invisible MenuVSL screen button
// sits exactly over each button we draw. The look of the menu is unchanged.
static const int MAX_TOUCH_BUTTONS = 12;
static IScreenButton* g_TouchButtons[MAX_TOUCH_BUTTONS] = {};
static int g_PendingTap = -1;
static bool g_Dragged = false;

static bool WriteBlankPng(const std::string& path) {
    static const unsigned char png[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,0x49,0x48,0x44,0x52,
        0x00,0x00,0x00,0x08,0x00,0x00,0x00,0x08,0x08,0x06,0x00,0x00,0x00,0xc4,0x0f,0xbe,
        0x8b,0x00,0x00,0x00,0x0d,0x49,0x44,0x41,0x54,0x78,0xda,0x63,0x60,0x18,0x05,0x20,
        0x00,0x00,0x01,0x08,0x00,0x01,0x5d,0xb7,0x19,0x0d,0x00,0x00,0x00,0x00,0x49,0x45,
        0x4e,0x44,0xae,0x42,0x60,0x82 };
    FILE* file = fopen(path.c_str(), "wb");
    if (!file) return false;
    bool ok = fwrite(png, 1, sizeof(png), file) == sizeof(png);
    fclose(file);
    return ok;
}

static void CreateTouchButtons() {
    if (g_TouchButtons[0]) return;
    auto* mv = MV(); if (!mv) return;
    std::string path = SSConfig::GetConfigFolder() + "/assets/touch_blank.png";
    if (!WriteBlankPng(path)) { Log::Error("CustomUI: cannot write " + path); return; }
    for (int i = 0; i < MAX_TOUCH_BUTTONS; ++i) {
        IScreenButton* b = mv->AddScreenButton(CVector2D(-5000.0f, -5000.0f), path, CVector2D(1.0f, 1.0f));
        if (!b) return;
        b->onClick = [i]() { g_PendingTap = i; };
        g_TouchButtons[i] = b;
    }
    Log::Info("CustomUI: MenuVSL touch buttons ready");
}

// Move the MenuVSL buttons over what is on screen now.
static void PlaceTouchButtons() {
    for (int i = 0; i < MAX_TOUCH_BUTTONS; ++i) {
        IScreenButton* b = g_TouchButtons[i];
        if (!b) continue;
        if (i < (int)g_Hits.size()) {
            const HitBtn& h = g_Hits[i];
            float cx = h.x + h.w * 0.5f, cy = h.y + h.h * 0.5f;
            float w = h.w, ht = h.h;
            FixedToScreen(cx, cy);
            FixedToScreen(w, ht);
            b->m_Position = CVector2D(cx, cy);
            b->m_Size = CVector2D(w, ht);
        } else {
            b->m_Position = CVector2D(-5000.0f, -5000.0f);
        }
    }
}

static void DrawFrame() {
    auto* mv = MV(); if (!mv) return;
    mv->DrawRect(CVector2D(g_PX - 3, g_PY - 3), CVector2D(g_PW + 6, g_PH + 6), COL_BORDER);
    mv->DrawRect(CVector2D(g_PX, g_PY), CVector2D(g_PW, g_PH), COL_NAVY);
    mv->DrawRect(CVector2D(g_PX, g_PY), CVector2D(g_PW, 3.0f), COL_GOLD);
    mv->DrawRect(CVector2D(g_PX, g_PY + g_PH - 3.0f), CVector2D(g_PW, 3.0f), COL_GOLD_DIM);
    float gx = g_PX + g_PW - 24.0f, gy = g_PY + g_PH - 24.0f;
    mv->DrawRect(CVector2D(gx, gy), CVector2D(20.0f, 20.0f), CRGBA(255, 200, 40, 180));
    mv->DrawString("~y~+", CVector2D(gx + 10.0f, gy + 2.0f), COL_WHITE, ALIGN_CENTER);
}

static void DrawHeader(const char* title, const char* subtitle) {
    auto* mv = MV(); if (!mv) return;
    mv->DrawRect(CVector2D(g_PX, g_PY + 3), CVector2D(g_PW, 58.0f), COL_HEADER);
    CSprite2d* logo = Branding::GetLogoSprite();
    if (logo && logo->m_pTexture)
        mv->DrawSprite(logo, CVector2D(g_PX + 10, g_PY + 8), CVector2D(42, 42));
    else {
        mv->DrawRect(CVector2D(g_PX + 12, g_PY + 10), CVector2D(38, 38), COL_GOLD);
        mv->DrawString("~y~*", CVector2D(g_PX + 31, g_PY + 18), CRGBA(8, 22, 60, 255), ALIGN_CENTER);
    }
    mv->DrawString(title, CVector2D(g_PX + 60, g_PY + 12), COL_WHITE, ALIGN_LEFT);
    if (subtitle && subtitle[0])
        mv->DrawString(subtitle, CVector2D(g_PX + 60, g_PY + 34), COL_GOLD, ALIGN_LEFT);
    mv->DrawRect(CVector2D(g_PX + 8, g_PY + 62), CVector2D(g_PW - 16, 2.0f), COL_GOLD);
}

static void DrawMenuItem(float& y, bool alt, const char* title, const char* sub,
                         bool locked, const char* lockRank, std::function<void()> onClick) {
    auto* mv = MV(); if (!mv) return;
    const float rx = g_PX + 10, rw = g_PW - 20, rh = 58.0f;
    CRGBA bg = locked ? CRGBA(22, 26, 40, 245) : (alt ? COL_NAVY_ROW2 : COL_NAVY_ROW);
    mv->DrawRect(CVector2D(rx, y), CVector2D(rw, rh), bg);
    mv->DrawRect(CVector2D(rx, y), CVector2D(4.0f, rh), locked ? COL_LOCKED : COL_GOLD);
    mv->DrawString(title, CVector2D(rx + 12, y + 6), locked ? COL_LOCKED : COL_WHITE, ALIGN_LEFT);
    mv->SetFontScale(1.15f, 1.55f);
    if (locked) {
        std::string s = std::string("~y~[LOCK] ") + (lockRank ? lockRank : "higher rank");
        mv->DrawString(s.c_str(), CVector2D(rx + 12, y + 34), COL_GOLD, ALIGN_LEFT);
    } else if (sub && sub[0]) {
        mv->DrawString(sub, CVector2D(rx + 12, y + 34), COL_GOLD, ALIGN_LEFT);
    }
    mv->ResetFontScale();
    if (!locked && onClick) AddHit(rx, y, rw, rh, std::move(onClick));
    y += rh + 6.0f;
}

static void DrawButton(float x, float y, float w, float h, const char* label, CRGBA bg, std::function<void()> onClick) {
    auto* mv = MV(); if (!mv) return;
    mv->DrawRect(CVector2D(x, y), CVector2D(w, h), bg);
    mv->DrawRect(CVector2D(x, y), CVector2D(w, 2.0f), COL_GOLD_DIM);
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
    mv->DrawRect(CVector2D(g_PX + 10, g_PY + 70), CVector2D(g_PW - 20, 26.0f), CRGBA(255, 200, 40, 230));
    mv->DrawString("~b~CAREER COMMAND", CVector2D(g_PX + g_PW * 0.5f, g_PY + 74), CRGBA(8, 22, 60, 255), ALIGN_CENTER);
    float y = g_PY + 104.0f;
    const float btnH = 38.0f, btnY = g_PY + g_PH - 50.0f;

    if (g_MainPage == 0) {
        bool p = RankAccess::Can(SSFeature::AgentProfile);
        DrawMenuItem(y, false, "~w~1. VIEW PROFILE", "~y~Career details and rank", !p, ShortRequired(SSFeature::AgentProfile), []() { Menu::OpenProfile(); });
        if (RankAccess::IsAgent()) {
            bool duty = RankAccess::Can(SSFeature::DutyToggle);
            if (Mod::m_Enabled)
                DrawMenuItem(y, true, "~w~2. GO OFF DUTY", "~y~Stand down from service", !duty, ShortRequired(SSFeature::DutyToggle), []() { Mod::ToggleDuty(false); Menu::ShowNotification("Off duty."); });
            else
                DrawMenuItem(y, true, "~w~2. GO ON DUTY", "~y~Report for duty", !duty, ShortRequired(SSFeature::DutyToggle), []() { Mod::ToggleDuty(true); Menu::ShowNotification("On duty."); });
        } else {
            DrawMenuItem(y, true, "~w~2. RECRUITMENT", "~y~Join the Secret Service", false, "", []() { Menu::OpenRecruitment(); });
        }
        bool basic = RankAccess::Can(SSFeature::BasicAssignments);
        DrawMenuItem(y, false, "~w~3. SECURITY PATROL", "~y~Junior field jobs", !basic, ShortRequired(SSFeature::BasicAssignments), []() { Menu::OpenAssignment(); });
        bool a = RankAccess::Can(SSFeature::AvailableAssignments);
        DrawMenuItem(y, true, "~w~4. ASSIGNMENTS", "~y~Available missions", !a, ShortRequired(SSFeature::AvailableAssignments), []() { Menu::OpenAssignment(); });
        bool act = RankAccess::Can(SSFeature::ActiveAssignment);
        DrawMenuItem(y, false, "~w~5. ACTIVE ASSIGNMENT", "~y~Current operation", !act, ShortRequired(SSFeature::ActiveAssignment), []() { Menu::OpenAssignment(); });
        DrawButton(g_PX + 14, btnY, 120, btnH, "~w~X  EXIT", CRGBA(50, 55, 75, 255), []() { Menu::Close(); });
        DrawButton(g_PX + g_PW - 140, btnY, 120, btnH, "~w~NEXT  >", COL_BTN_BLUE, []() { g_MainPage = 1; });
    } else {
        bool vip = RankAccess::Can(SSFeature::VipEscort);
        DrawMenuItem(y, false, "~w~6. VIP PROTECTION", "~y~Escort and motorcade", !vip, ShortRequired(SSFeature::VipEscort), []() { Menu::ShowNotification("VIP Protection — soon"); });
        bool team = RankAccess::Can(SSFeature::SecurityTeam);
        DrawMenuItem(y, true, "~w~7. SECURITY TEAM", "~y~Bodyguards and commands", !team, ShortRequired(SSFeature::SecurityTeam), []() { Menu::ShowNotification("Security Team — soon"); });
        bool veh = RankAccess::Can(SSFeature::VehicleManagement);
        DrawMenuItem(y, false, "~w~8. DEPT. SERVICES", "~y~Gear, transport, support", !veh, ShortRequired(SSFeature::VehicleManagement), []() { Menu::OpenDeptServices(); });
        bool radio = RankAccess::Can(SSFeature::RadioDispatch);
        DrawMenuItem(y, true, "~w~9. RADIO DISPATCH", "~y~Alerts and orders", !radio, ShortRequired(SSFeature::RadioDispatch), []() { Menu::OpenRadio(); });
        DrawMenuItem(y, false, "~w~10. AGENT COMMANDS", "~y~Duty and options", false, "", []() { Menu::OpenAgentCommands(); });
        DrawButton(g_PX + 14, btnY, 120, btnH, "~w~<  PREV", COL_BTN_BLUE, []() { g_MainPage = 0; });
        DrawButton(g_PX + g_PW - 130, btnY, 110, btnH, "~w~X  EXIT", CRGBA(50, 55, 75, 255), []() { Menu::Close(); });
    }
}

static void DrawRecruitment() {
    ClearHits(); DrawFrame();
    DrawHeader("~w~U.S. SECRET SERVICE", "~y~RECRUITMENT CENTER");
    auto* mv = MV(); if (!mv) return;
    float picX = g_PX + 14, picY = g_PY + 78, picW = 140.0f, picH = 180.0f;
    mv->DrawRect(CVector2D(picX - 2, picY - 2), CVector2D(picW + 4, picH + 4), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(16, 24, 48, 255));
    if (g_AgentOk && g_AgentSprite.m_pTexture)
        mv->DrawSprite(&g_AgentSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~PHOTO", CVector2D(picX + picW * 0.5f, picY + 75), COL_GOLD, ALIGN_CENTER);
    float tx = picX + picW + 14;
    DrawTextLine(tx, g_PY + 82, "~y~JOIN THE SERVICE", COL_GOLD);
    DrawTextLine(tx, g_PY + 108, "~w~Serve your country.", COL_WHITE);
    DrawTextLine(tx, g_PY + 128, "~w~Protect leaders.", COL_WHITE);
    DrawTextLine(tx, g_PY + 156, "~y~Requirements:", COL_GOLD);
    DrawTextLine(tx, g_PY + 180, "~w~• Age 18+", COL_MUTED);
    DrawTextLine(tx, g_PY + 200, "~w~• Good conduct", COL_MUTED);
    DrawTextLine(tx, g_PY + 220, "~w~• Clearance", COL_MUTED);
    DrawTextLine(tx, g_PY + 250, "~y~Start: ~w~Junior Agent", COL_WHITE);
    float by = g_PY + g_PH - 52;
    if (Mod::m_IsAgent) {
        DrawTextLine(g_PX + 14, by - 24, "~g~Already an agent.", COL_GREEN);
        DrawButton(g_PX + 14, by, 120, 36, "~w~B  BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
    } else {
        DrawButton(g_PX + 14, by, 140, 36, "~w~APPLY NOW", COL_BTN_GREEN, []() {
            if (SecretServiceHQ::IsWaitingForRecruitChoice()) SecretServiceHQ::AcceptRecruitment();
            else Mod::JoinAgency();
            Menu::ShowNotification("Welcome, Junior Agent."); Menu::OpenMain();
        });
        DrawButton(g_PX + 170, by, 110, 36, "~w~CANCEL", CRGBA(50, 60, 90, 255), []() {
            if (SecretServiceHQ::IsWaitingForRecruitChoice()) { SecretServiceHQ::DeclineRecruitment(); Menu::Close(); }
            else Menu::OpenMain();
        });
    }
}

static void DrawProfile() {
    ClearHits(); DrawFrame();
    DrawHeader("~w~CAREER PROFILE", "~y~AGENT INFORMATION");
    auto* mv = MV(); if (!mv) return;
    float picX = g_PX + 14, picY = g_PY + 76, picW = 120.0f, picH = 150.0f;
    mv->DrawRect(CVector2D(picX - 2, picY - 2), CVector2D(picW + 4, picH + 4), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(16, 24, 48, 255));
    if (g_AgentOk && g_AgentSprite.m_pTexture)
        mv->DrawSprite(&g_AgentSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~PHOTO", CVector2D(picX + picW * 0.5f, picY + 60), COL_GOLD, ALIGN_CENTER);
    float tx = picX + picW + 14;
    if (!RankAccess::Can(SSFeature::AgentProfile)) {
        DrawTextLine(tx, g_PY + 100, "~r~No profile yet.", COL_RED);
        DrawTextLine(tx, g_PY + 126, "~w~Enlist first.", COL_MUTED);
    } else {
        DrawTextLine(tx, g_PY + 82, ("~w~Name  ~y~" + AgentProfile::m_AgentName).c_str(), COL_WHITE);
        DrawTextLine(tx, g_PY + 106, ("~w~Rank  ~y~" + std::string(SHORT_RANK[std::max(0, RankAccess::RankIndex())])).c_str(), COL_WHITE);
        DrawTextLine(tx, g_PY + 130, ("~w~ID  ~y~USSS-" + std::to_string(1000 + AgentProfile::m_Reputation)).c_str(), COL_WHITE);
        DrawTextLine(tx, g_PY + 154, "~w~Dept  ~y~Pres. Security", COL_WHITE);
        DrawTextLine(tx, g_PY + 178, Mod::m_Enabled ? "~w~Status  ~g~ON DUTY" : "~w~Status  ~w~OFF DUTY", COL_WHITE);
        DrawTextLine(tx, g_PY + 202, ("~w~Rep  ~y~" + std::to_string(AgentProfile::m_Reputation)).c_str(), COL_WHITE);
    }
    DrawTextLine(g_PX + 14, g_PY + g_PH - 88, "~s~Integrity. Vigilance. Excellence.", COL_MUTED);
    DrawButton(g_PX + 14, g_PY + g_PH - 50, 120, 36, "~w~B  BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawAssignment() {
    ClearHits(); DrawFrame();
    DrawHeader("~w~ACTIVE ASSIGNMENT", "~y~CURRENT OPERATION");
    auto* mv = MV(); if (!mv) return;
    float picX = g_PX + 14, picY = g_PY + 76, picW = g_PW - 28, picH = 110.0f;
    mv->DrawRect(CVector2D(picX - 2, picY - 2), CVector2D(picW + 4, picH + 4), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(16, 24, 48, 255));
    if (g_MissionOk && g_MissionSprite.m_pTexture)
        mv->DrawSprite(&g_MissionSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~MISSION PHOTO", CVector2D(picX + picW * 0.5f, picY + 42), COL_GOLD, ALIGN_CENTER);
    float ty = picY + picH + 14;
    if (!RankAccess::Can(SSFeature::BasicAssignments))
        DrawTextLine(g_PX + 14, ty, "~r~Join as Junior Agent first.", COL_RED);
    else if (!RankAccess::Can(SSFeature::ActiveAssignment)) {
        DrawTextLine(g_PX + 14, ty, "~y~Junior: Security Patrol only", COL_GOLD);
        DrawTextLine(g_PX + 14, ty + 24, "~w~More jobs at Special Agent", COL_WHITE);
    } else if (!Mod::m_Enabled) {
        DrawTextLine(g_PX + 14, ty, "~w~No active operation.", COL_WHITE);
        DrawTextLine(g_PX + 14, ty + 24, "~y~Go ON DUTY first.", COL_GOLD);
    } else {
        DrawTextLine(g_PX + 14, ty, "~w~Op: ~y~City Hall Watch", COL_WHITE);
        DrawTextLine(g_PX + 14, ty + 24, "~w~Loc: ~y~LS City Hall", COL_WHITE);
        DrawTextLine(g_PX + 14, ty + 48, "~w~Status: ~g~In Progress", COL_WHITE);
    }
    DrawButton(g_PX + 14, g_PY + g_PH - 50, 120, 36, "~w~B  BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawRadio() {
    ClearHits(); DrawFrame();
    DrawHeader("~w~RADIO DISPATCH", "~y~COMMUNICATIONS");
    float y = g_PY + 80;
    if (!RankAccess::Can(SSFeature::RadioDispatch)) {
        DrawTextLine(g_PX + 14, y, "~y~[LOCK] Required:", COL_GOLD);
        DrawTextLine(g_PX + 14, y + 26, ShortRequired(SSFeature::RadioDispatch), COL_WHITE);
    } else {
        DrawTextLine(g_PX + 14, y, "~g~Channel open.", COL_GREEN);
        DrawTextLine(g_PX + 14, y + 28, "~w~Dispatch online.", COL_WHITE);
        DrawButton(g_PX + 14, y + 70, 160, 36, "~w~ACKNOWLEDGE", COL_BTN_BLUE, []() { Menu::ShowNotification("Copy that, Dispatch."); });
    }
    DrawButton(g_PX + 14, g_PY + g_PH - 50, 120, 36, "~w~B  BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawDept() {
    ClearHits(); DrawFrame();
    DrawHeader("~w~DEPARTMENT SERVICES", "~y~SERVICES & SUPPORT");
    float y = g_PY + 80;
    if (!RankAccess::Can(SSFeature::VehicleManagement)) {
        DrawTextLine(g_PX + 14, y, "~y~[LOCK] Required:", COL_GOLD);
        DrawTextLine(g_PX + 14, y + 26, ShortRequired(SSFeature::VehicleManagement), COL_WHITE);
    } else {
        DrawMenuItem(y, false, "~w~Security Briefings", "~y~Latest updates", false, "", []() { Menu::ShowNotification("Briefings — soon"); });
        DrawMenuItem(y, true, "~w~Training Programs", "~y~Improve skills", false, "", []() { Menu::ShowNotification("Training — soon"); });
        DrawMenuItem(y, false, "~w~Equipment Access", "~y~Authorized gear", false, "", []() { Menu::ShowNotification("Equipment — soon"); });
        DrawMenuItem(y, true, "~w~Special Transport", "~y~Official vehicles", false, "", []() { Menu::ShowNotification("Transport — soon"); });
        DrawMenuItem(y, false, "~w~Emergency Support", "~y~Immediate help", false, "", []() { Menu::ShowNotification("Emergency — soon"); });
    }
    DrawButton(g_PX + 14, g_PY + g_PH - 50, 120, 36, "~w~B  BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawAgentCmds() {
    ClearHits(); DrawFrame();
    DrawHeader("~w~AGENT COMMANDS", "~y~DUTY AND OPTIONS");
    float y = g_PY + 80;
    if (!RankAccess::Can(SSFeature::DutyToggle))
        DrawTextLine(g_PX + 14, y, "~r~Not an agent yet.", COL_RED);
    else {
        if (Mod::m_Enabled)
            DrawMenuItem(y, false, "~w~GO OFF DUTY", "~y~Stand down", false, "", []() { Mod::ToggleDuty(false); });
        else
            DrawMenuItem(y, false, "~w~GO ON DUTY", "~y~Report for duty", false, "", []() { Mod::ToggleDuty(true); });
        DrawMenuItem(y, true, "~w~OPEN PROFILE", "~y~Career file", false, "", []() { Menu::OpenProfile(); });
        DrawMenuItem(y, false, "~w~ABOUT", "~y~Credits and version", false, "", []() { Mod::ShowCredits(); });
    }
    DrawButton(g_PX + 14, g_PY + g_PH - 50, 120, 36, "~w~B  BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

void CustomUI::Init() {
    g_ExtraTried = false; g_ExtraTexDelay = 2500; g_AgentOk = false; g_MissionOk = false;
    g_MainPage = 0; g_PanelDragging = false; g_PanelResizing = false;
    float px, py, pw, ph;
    if (SSConfig::GetPanelPos(px, py, pw, ph)) {
        g_PX = px; g_PY = py; g_PW = pw; g_PH = ph;
        ClampPanel();
    }
    Log::Info("CustomUI::Init — SAADOX-safe touch (screen-space hits)");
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
    if (!Menu::m_Visible) return;
    extern bool* userPaused; extern bool* codePaused;
    if ((userPaused && *userPaused) || (codePaused && *codePaused)) return;
    if (!g_ExtraTried) { g_ExtraTexDelay -= dt; if (g_ExtraTexDelay <= 0) TryLoadExtraTextures(); }

    CreateTouchButtons();

    // Run the press MenuVSL reported.
    if (g_PendingTap >= 0) {
        int tapped = g_PendingTap;
        g_PendingTap = -1;
        if (!g_Dragged && tapped < (int)g_Hits.size()) {
            auto action = g_Hits[tapped].onClick;
            if (action) action();
            if (!Menu::m_Visible) HideTouchButtons();
            return;
        }
    }

    float rawX, rawY;
    GetTouchRaw(rawX, rawY);
    bool down = Input::IsTouchDown();

    float fx = rawX, fy = rawY;
    ScreenToFixed(fx, fy);

    bool inHeader = TouchInFixedRect(rawX, rawY, g_PX, g_PY, g_PW, 64.0f, 16.0f);
    bool inGrip = TouchInFixedRect(rawX, rawY, g_PX + g_PW - 40.0f, g_PY + g_PH - 40.0f, 44.0f, 44.0f, 16.0f);

    if (down && !g_Pressing) {
        g_Pressing = true;
        g_Dragged = false;
        g_Classified = false;
        g_DownMs = 0;
        g_PanelDragging = false;
        g_PanelResizing = false;
    }
    if (down && !g_Classified) {
        g_DownMs += dt;
        if (g_DownMs >= TOUCH_SETTLE_MS) {
            g_Classified = true;
            g_PressX = fx; g_PressY = fy;
            if (inGrip) {
                g_PanelResizing = true;
                g_ResizeStartW = g_PW; g_ResizeStartH = g_PH;
                g_ResizeStartTX = fx; g_ResizeStartTY = fy;
            } else if (inHeader) {
                g_PanelDragging = true;
                g_PanelDragOffX = fx - g_PX;
                g_PanelDragOffY = fy - g_PY;
            }
        }
    }
    if (down) {
        if (g_PanelDragging || g_PanelResizing) {
            float dx = fx - g_PressX, dy = fy - g_PressY;
            if (dx * dx + dy * dy >= 20.0f * 20.0f) g_Dragged = true;
        }
        if (g_PanelResizing) {
            g_PW = g_ResizeStartW + (fx - g_ResizeStartTX);
            g_PH = g_ResizeStartH + (fy - g_ResizeStartTY);
            ClampPanel();
        } else if (g_PanelDragging) {
            g_PX = fx - g_PanelDragOffX;
            g_PY = fy - g_PanelDragOffY;
            ClampPanel();
        }
    }
    if (!down && g_Pressing) {
        bool wasDragOrResize = g_PanelDragging || g_PanelResizing;
        if (wasDragOrResize)
            SSConfig::SetPanelPos(g_PX, g_PY, g_PW, g_PH);
        g_PanelDragging = false;
        g_PanelResizing = false;
        g_Pressing = false;

        if (wasDragOrResize && g_Classified) {
            float dx = fx - g_PressX, dy = fy - g_PressY;
            // A real drag must not also press the button it ends on.
            if (dx * dx + dy * dy >= 20.0f * 20.0f) g_Dragged = true;
        }
    }
}

void CustomUI::HideTouchButtons() {
    g_PendingTap = -1;
    ClearHits();
    PlaceTouchButtons();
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
    PlaceTouchButtons();
}
