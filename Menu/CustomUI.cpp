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

#include "menuvsl/IMenuVSL.h"

#include <string>
#include <vector>
#include <functional>
#include <sys/stat.h>
#include <cmath>

struct RwTexture;

// ---- layout (MenuVSL fixed-scale space, ~960 wide feel) ----
static const float PX = 70.0f;
static const float PY = 36.0f;
static const float PW = 540.0f;
static const float PH = 500.0f;

static const CRGBA COL_NAVY(8, 22, 60, 245);
static const CRGBA COL_NAVY_ROW(12, 32, 78, 230);
static const CRGBA COL_NAVY_ROW2(10, 28, 70, 230);
static const CRGBA COL_GOLD(255, 200, 40, 255);
static const CRGBA COL_GOLD_DIM(200, 160, 30, 255);
static const CRGBA COL_WHITE(255, 255, 255, 255);
static const CRGBA COL_MUTED(170, 185, 210, 255);
static const CRGBA COL_GREEN(60, 200, 100, 255);
static const CRGBA COL_RED(210, 70, 70, 255);
static const CRGBA COL_BTN_BLUE(40, 90, 180, 255);
static const CRGBA COL_BORDER(255, 200, 40, 255);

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

static CSprite2d g_AgentSprite;
static CSprite2d g_MissionSprite;
static bool g_AgentOk = false;
static bool g_MissionOk = false;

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

static void DrawFrame()
{
    auto* mv = MV();
    if (!mv) return;

    // Outer gold border
    mv->DrawRect(CVector2D(PX - 4, PY - 4), CVector2D(PW + 8, PH + 8), COL_BORDER);
    // Inner navy panel
    mv->DrawRect(CVector2D(PX, PY), CVector2D(PW, PH), COL_NAVY);
    // Top gold accent bar
    mv->DrawRect(CVector2D(PX, PY), CVector2D(PW, 4.0f), COL_GOLD);
    // Bottom gold line
    mv->DrawRect(CVector2D(PX, PY + PH - 4.0f), CVector2D(PW, 4.0f), COL_GOLD_DIM);
}

static void DrawHeader(const char* title, const char* subtitle)
{
    auto* mv = MV();
    if (!mv) return;

    // Header band
    mv->DrawRect(CVector2D(PX, PY + 4), CVector2D(PW, 72.0f), CRGBA(6, 16, 48, 255));

    // Badge / logo
    CSprite2d* logo = Branding::GetLogoSprite();
    if (logo && logo->m_pTexture)
    {
        mv->DrawSprite(logo, CVector2D(PX + 14, PY + 12), CVector2D(52, 52));
    }
    else
    {
        // Gold star placeholder
        mv->DrawRect(CVector2D(PX + 18, PY + 16), CVector2D(44, 44), COL_GOLD);
        mv->DrawString("~y~*", CVector2D(PX + 40, PY + 26), CRGBA(8, 22, 60, 255), ALIGN_CENTER);
    }

    mv->DrawString(title, CVector2D(PX + 78, PY + 16), COL_GOLD, ALIGN_LEFT);
    if (subtitle && subtitle[0])
        mv->DrawString(subtitle, CVector2D(PX + 78, PY + 42), COL_MUTED, ALIGN_LEFT);

    // Gold underline under header
    mv->DrawRect(CVector2D(PX + 10, PY + 76), CVector2D(PW - 20, 2.0f), COL_GOLD_DIM);
}

static void DrawRow(float y, bool alt, const char* left, const char* right, std::function<void()> onClick)
{
    auto* mv = MV();
    if (!mv) return;

    const float rx = PX + 12;
    const float rw = PW - 24;
    const float rh = 44.0f;

    mv->DrawRect(CVector2D(rx, y), CVector2D(rw, rh), alt ? COL_NAVY_ROW2 : COL_NAVY_ROW);
    // left gold pip
    mv->DrawRect(CVector2D(rx, y), CVector2D(4.0f, rh), COL_GOLD);

    mv->DrawString(left, CVector2D(rx + 16, y + 12), COL_WHITE, ALIGN_LEFT);
    if (right && right[0])
        mv->DrawString(right, CVector2D(rx + 200, y + 12), COL_MUTED, ALIGN_LEFT);

    AddHit(rx, y, rw, rh, std::move(onClick));
}

static void DrawButton(float x, float y, float w, float h, const char* label, CRGBA bg, std::function<void()> onClick)
{
    auto* mv = MV();
    if (!mv) return;

    mv->DrawRect(CVector2D(x, y), CVector2D(w, h), bg);
    // gold edge
    mv->DrawRect(CVector2D(x, y), CVector2D(w, 2.0f), COL_GOLD_DIM);
    mv->DrawString(label, CVector2D(x + w * 0.5f, y + h * 0.28f), COL_WHITE, ALIGN_CENTER);
    AddHit(x, y, w, h, std::move(onClick));
}

static void DrawTextLine(float x, float y, const char* t, CRGBA c)
{
    if (auto* mv = MV())
        mv->DrawString(t, CVector2D(x, y), c, ALIGN_LEFT);
}

// ---- screens ----

static void DrawMain()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~U.S. SECRET SERVICE", "~w~PROTECT  ·  SERVE  ·  DEFEND");

    auto* mv = MV();
    if (!mv) return;

    mv->DrawString("~y~CAREER COMMAND", CVector2D(PX + 16, PY + 88), COL_GOLD, ALIGN_LEFT);

    float y = PY + 118;
    const float step = 48.0f;

    DrawRow(y, false, "~y~1. VIEW PROFILE", "~s~Career details & rank", []() { Menu::OpenProfile(); });
    y += step;
    DrawRow(y, true, "~y~2. ACTIVE ASSIGNMENT", "~s~Current mission", []() { Menu::OpenAssignment(); });
    y += step;
    DrawRow(y, false, "~y~3. RADIO & DISPATCH", "~s~Alerts & updates", []() { Menu::OpenRadio(); });
    y += step;
    DrawRow(y, true, "~y~4. DEPARTMENT SERVICES", "~s~Support tools", []() { Menu::OpenDeptServices(); });
    y += step;
    DrawRow(y, false, "~y~5. RECRUITMENT", "~s~Join the Service", []() { Menu::OpenRecruitment(); });
    y += step;
    DrawRow(y, true, "~y~6. AGENT COMMANDS", "~s~Duty & options", []() { Menu::OpenAgentCommands(); });
    y += step + 10;

    DrawButton(PX + 20, y, 160, 40, "~w~EXIT", CRGBA(50, 55, 75, 255), []() {
        Menu::Close();
    });
}

static void DrawRecruitment()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~U.S. SECRET SERVICE", "~y~RECRUITMENT CENTER");

    auto* mv = MV();
    if (!mv) return;

    // Portrait box
    float picX = PX + 20, picY = PY + 95, picW = 150, picH = 180;
    mv->DrawRect(CVector2D(picX - 2, picY - 2), CVector2D(picW + 4, picH + 4), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(20, 30, 55, 255));
    if (g_AgentOk && g_AgentSprite.m_pTexture)
        mv->DrawSprite(&g_AgentSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~AGENT", CVector2D(picX + picW * 0.5f, picY + picH * 0.42f), COL_GOLD, ALIGN_CENTER);

    float tx = picX + picW + 18;
    DrawTextLine(tx, PY + 100, "~y~JOIN THE U.S. SECRET SERVICE", COL_GOLD);
    DrawTextLine(tx, PY + 130, "~w~Serve your country.", COL_WHITE);
    DrawTextLine(tx, PY + 152, "~w~Protect national leaders.", COL_WHITE);
    DrawTextLine(tx, PY + 174, "~w~Uphold integrity.", COL_WHITE);

    DrawTextLine(tx, PY + 210, "~y~Requirements:", COL_GOLD);
    DrawTextLine(tx, PY + 234, "~w~· 18+ years", COL_MUTED);
    DrawTextLine(tx, PY + 256, "~w~· Good conduct", COL_MUTED);
    DrawTextLine(tx, PY + 278, "~w~· Security clearance", COL_MUTED);

    float by = PY + PH - 70;
    if (Mod::m_IsAgent)
    {
        DrawTextLine(PX + 20, by - 30, "~g~You are already an agent.", COL_GREEN);
        DrawButton(PX + 20, by, 140, 40, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
    }
    else
    {
        DrawButton(PX + 20, by, 180, 42, "~g~APPLY NOW", CRGBA(30, 140, 70, 255), []() {
            if (SecretServiceHQ::IsWaitingForRecruitChoice())
                SecretServiceHQ::AcceptRecruitment();
            else
                Mod::JoinAgency();
            Menu::ShowNotification("Welcome to the Secret Service, Agent.");
            Menu::OpenMain();
        });
        DrawButton(PX + 220, by, 140, 42, "~w~CANCEL", CRGBA(50, 60, 90, 255), []() {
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
    DrawHeader("~y~CAREER PROFILE", "~y~AGENT INFORMATION");

    auto* mv = MV();
    if (!mv) return;

    float picX = PX + 20, picY = PY + 95, picW = 140, picH = 160;
    mv->DrawRect(CVector2D(picX - 2, picY - 2), CVector2D(picW + 4, picH + 4), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(20, 30, 55, 255));
    if (g_AgentOk && g_AgentSprite.m_pTexture)
        mv->DrawSprite(&g_AgentSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~ID", CVector2D(picX + picW * 0.5f, picY + picH * 0.42f), COL_GOLD, ALIGN_CENTER);

    float tx = picX + picW + 20;
    if (!Mod::m_IsAgent)
    {
        DrawTextLine(tx, PY + 110, "~r~No active profile.", COL_RED);
        DrawTextLine(tx, PY + 140, "~w~Enlist via Recruitment.", COL_MUTED);
    }
    else
    {
        DrawTextLine(tx, PY + 100, ("~w~Name:  ~y~" + AgentProfile::m_AgentName).c_str(), COL_WHITE);
        DrawTextLine(tx, PY + 128, ("~w~Rank:  ~y~" + AgentProfile::GetRankName()).c_str(), COL_WHITE);
        DrawTextLine(tx, PY + 156, ("~w~ID:  ~y~USSS-" + std::to_string(1000 + AgentProfile::m_Reputation)).c_str(), COL_WHITE);
        DrawTextLine(tx, PY + 184, "~w~Department:  ~y~Presidential Security", COL_WHITE);
        std::string st = Mod::m_Enabled ? "~g~Active (ON DUTY)" : "~w~Active (OFF DUTY)";
        DrawTextLine(tx, PY + 212, ("~w~Status:  " + st).c_str(), COL_WHITE);
        DrawTextLine(tx, PY + 240, ("~w~Reputation:  ~y~" + std::to_string(AgentProfile::m_Reputation)).c_str(), COL_WHITE);
        DrawTextLine(tx, PY + 268, ("~w~Protections:  ~y~" + std::to_string(AgentProfile::m_SuccessfulProtections)).c_str(), COL_WHITE);
    }

    DrawTextLine(PX + 20, PY + PH - 100, "~s~Integrity. Vigilance. Excellence.", COL_MUTED);
    DrawButton(PX + 20, PY + PH - 70, 140, 40, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawAssignment()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~ACTIVE ASSIGNMENT", "~y~CURRENT OPERATION");

    auto* mv = MV();
    if (!mv) return;

    float picX = PX + 20, picY = PY + 95, picW = 200, picH = 120;
    mv->DrawRect(CVector2D(picX - 2, picY - 2), CVector2D(picW + 4, picH + 4), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(20, 30, 55, 255));
    if (g_MissionOk && g_MissionSprite.m_pTexture)
        mv->DrawSprite(&g_MissionSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~OP", CVector2D(picX + picW * 0.5f, picY + picH * 0.4f), COL_GOLD, ALIGN_CENTER);

    float tx = picX + picW + 18;
    if (!Mod::m_IsAgent)
    {
        DrawTextLine(tx, PY + 110, "~r~Agents only.", COL_RED);
    }
    else if (!Mod::m_Enabled)
    {
        DrawTextLine(tx, PY + 110, "~w~No active operation.", COL_WHITE);
        DrawTextLine(tx, PY + 140, "~w~Go ON DUTY first.", COL_MUTED);
    }
    else
    {
        DrawTextLine(tx, PY + 100, "~w~Operation: ~y~City Hall Watch", COL_WHITE);
        DrawTextLine(tx, PY + 128, "~w~Location: ~y~LS City Hall", COL_WHITE);
        DrawTextLine(tx, PY + 156, "~w~Objective: ~y~Stand ready", COL_WHITE);
        DrawTextLine(tx, PY + 184, "~w~Status: ~g~In Progress", COL_WHITE);
    }

    float by = PY + PH - 70;
    DrawButton(PX + 20, by, 160, 40, "~b~VIEW MAP", COL_BTN_BLUE, []() {
        Menu::ShowNotification("HQ marked — LS City Hall.");
    });
    DrawButton(PX + 200, by, 180, 40, "~r~ABORT MISSION", COL_RED, []() {
        if (Mod::m_Enabled) Mod::ToggleDuty(false);
        Menu::ShowNotification("Standing down.");
    });
    DrawButton(PX + 400, by, 120, 40, "~w~BACK", CRGBA(50, 60, 90, 255), []() { Menu::OpenMain(); });
}

static void DrawRadio()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~RADIO & DISPATCH", "~y~DISPATCH CHANNEL");

    DrawTextLine(PX + 24, PY + 100, "~w~Listen to updates and respond to alerts.", COL_MUTED);

    if (!Mod::m_IsAgent)
    {
        DrawTextLine(PX + 24, PY + 140, "~r~Radio restricted to agents.", COL_RED);
    }
    else
    {
        DrawTextLine(PX + 24, PY + 140, "~g~Channel open.", COL_GREEN);
        DrawTextLine(PX + 24, PY + 175, "~s~[DISPATCH] All units maintain awareness.", COL_MUTED);
        DrawTextLine(PX + 24, PY + 200, "~s~[DISPATCH] HQ secure at City Hall.", COL_MUTED);
        DrawTextLine(PX + 24, PY + 225, "~s~Live radio net — coming soon.", COL_MUTED);

        DrawButton(PX + 24, PY + 280, 200, 42, "~w~ACKNOWLEDGE", COL_BTN_BLUE, []() {
            Menu::ShowNotification("Copy that, Dispatch.");
        });
    }

    DrawButton(PX + 20, PY + PH - 70, 140, 40, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawDept()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~DEPARTMENT SERVICES", "~y~SERVICES & SUPPORT");

    float y = PY + 100;
    const float step = 48.0f;

    auto row = [&](const char* t, const char* d) {
        DrawRow(y, ((int)y % 96) < 48, t, d, [d]() { Menu::ShowNotification(d); });
        y += step;
    };

    row("~w~Security Briefings", "~s~Latest security updates");
    row("~w~Training Programs", "~s~Improve your skills");
    row("~w~Equipment Access", "~s~Authorized gear");
    row("~w~Special Transport", "~s~Official transport");
    row("~w~Emergency Support", "~s~Immediate assistance");

    DrawButton(PX + 20, PY + PH - 70, 140, 40, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawAgentCmds()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~AGENT COMMANDS", "~y~MANAGE AGENT OPTIONS");

    if (!Mod::m_IsAgent)
    {
        DrawTextLine(PX + 24, PY + 120, "~r~Not an agent yet.", COL_RED);
        DrawTextLine(PX + 24, PY + 150, "~w~Use Recruitment to apply.", COL_MUTED);
    }
    else
    {
        float y = PY + 110;
        if (Mod::m_Enabled)
            DrawRow(y, false, "~r~GO OFF DUTY", "~s~Stand down", []() {
                Mod::ToggleDuty(false);
            });
        else
            DrawRow(y, false, "~g~GO ON DUTY", "~s~Report for duty", []() {
                Mod::ToggleDuty(true);
            });

        y += 55;
        DrawRow(y, true, "~w~OPEN PROFILE", "~s~Career file", []() { Menu::OpenProfile(); });
        y += 55;
        DrawRow(y, false, "~w~ABOUT / CREDITS", "~s~Mod info", []() { Mod::ShowCredits(); });
    }

    DrawButton(PX + 20, PY + PH - 70, 140, 40, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

// ---- public ----

void CustomUI::Init()
{
    g_ExtraTried = false;
    g_ExtraTexDelay = 2500;
    g_AgentOk = false;
    g_MissionOk = false;
    Log::Info("CustomUI::Init — mockup-style panels ready");
}

static void* LoadTexSafe(IMenuVSL* mv, const std::string& path, const char* name)
{
    struct stat st;
    if (stat(path.c_str(), &st) != 0) return nullptr;
    if (st.st_size > 400 * 1024)
    {
        Log::Error(std::string("CustomUI: ") + name + " too large — skip");
        return nullptr;
    }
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
        Log::Info("CustomUI: loaded agent.png");
    }
    if (void* t = LoadTexSafe(mv, base + "mission.png", "ss_mission"))
    {
        g_MissionSprite.m_pTexture = reinterpret_cast<RwTexture*>(t);
        g_MissionOk = true;
        Log::Info("CustomUI: loaded mission.png");
    }
}

void CustomUI::Update(int dt)
{
    if (!Menu::m_Visible) return;
    auto* mv = MV();
    if (!mv) return;

    if (!g_ExtraTried)
    {
        g_ExtraTexDelay -= dt;
        if (g_ExtraTexDelay <= 0)
            TryLoadExtraTextures();
    }

    float tx = Input::GetTouchX();
    float ty = Input::GetTouchY();
    bool down = Input::IsTouchDown();

    if (down && !g_Pressing)
    {
        g_Pressing = true;
        g_PressX = tx;
        g_PressY = ty;
    }

    if (!down && g_Pressing)
    {
        g_Pressing = false;
        // tap (not big drag)
        float dx = tx - g_PressX;
        float dy = ty - g_PressY;
        if (dx * dx + dy * dy < 25 * 25)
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

void CustomUI::Draw()
{
    if (!Menu::m_Visible) return;
    auto* mv = MV();
    if (!mv) return;

    mv->SetDrawWithFixedScale(true);

    // Dim world behind menu
    mv->DrawRect(CVector2D(0, 0), CVector2D(1200, 800), CRGBA(0, 0, 0, 140));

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
