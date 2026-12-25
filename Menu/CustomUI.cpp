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

struct RwTexture;

// Compact panel on the RIGHT (does not cover whole screen)
static const float PW = 360.0f;
static const float PH = 420.0f;
static const float PX = 560.0f; // right side
static const float PY = 50.0f;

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
static const CRGBA COL_LOCKED(90, 95, 110, 255);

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
static int g_MainPage = 0; // 0 = first half of list, 1 = second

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

// Rank gates (Junior = few features; higher ranks unlock more)
static int RankLevel()
{
    if (!Mod::m_IsAgent) return -1;
    return static_cast<int>(AgentProfile::m_Rank);
}

static bool CanUseProfile()      { return Mod::m_IsAgent; }
static bool CanUseAssignment()   { return RankLevel() >= (int)AgentRank::SpecialAgent; }
static bool CanUseRadio()        { return RankLevel() >= (int)AgentRank::SeniorSpecialAgent; }
static bool CanUseDept()         { return RankLevel() >= (int)AgentRank::SupervisorySpecialAgent; }
static bool CanUseAgentCmds()    { return Mod::m_IsAgent; }
static bool CanUseRecruitment()  { return true; } // civilians apply; agents see status

static void DrawFrame()
{
    auto* mv = MV();
    if (!mv) return;

    mv->DrawRect(CVector2D(PX - 3, PY - 3), CVector2D(PW + 6, PH + 6), COL_BORDER);
    mv->DrawRect(CVector2D(PX, PY), CVector2D(PW, PH), COL_NAVY);
    mv->DrawRect(CVector2D(PX, PY), CVector2D(PW, 3.0f), COL_GOLD);
    mv->DrawRect(CVector2D(PX, PY + PH - 3.0f), CVector2D(PW, 3.0f), COL_GOLD_DIM);
}

static void DrawHeader(const char* title, const char* subtitle)
{
    auto* mv = MV();
    if (!mv) return;

    mv->DrawRect(CVector2D(PX, PY + 3), CVector2D(PW, 58.0f), CRGBA(6, 16, 48, 255));

    CSprite2d* logo = Branding::GetLogoSprite();
    if (logo && logo->m_pTexture)
        mv->DrawSprite(logo, CVector2D(PX + 10, PY + 10), CVector2D(42, 42));
    else
    {
        mv->DrawRect(CVector2D(PX + 12, PY + 12), CVector2D(38, 38), COL_GOLD);
        mv->DrawString("~y~*", CVector2D(PX + 31, PY + 20), CRGBA(8, 22, 60, 255), ALIGN_CENTER);
    }

    mv->DrawString(title, CVector2D(PX + 62, PY + 12), COL_GOLD, ALIGN_LEFT);
    if (subtitle && subtitle[0])
        mv->DrawString(subtitle, CVector2D(PX + 62, PY + 34), COL_MUTED, ALIGN_LEFT);

    mv->DrawRect(CVector2D(PX + 8, PY + 62), CVector2D(PW - 16, 2.0f), COL_GOLD_DIM);
}

// Title on top, yellow description UNDER (no side-by-side overlap)
static void DrawMenuItem(float& y, bool alt, const char* title, const char* yellowSub,
                         bool locked, std::function<void()> onClick)
{
    auto* mv = MV();
    if (!mv) return;

    const float rx = PX + 10;
    const float rw = PW - 20;
    const float rh = 52.0f;

    CRGBA bg = locked ? CRGBA(25, 28, 40, 240) : (alt ? COL_NAVY_ROW2 : COL_NAVY_ROW);
    mv->DrawRect(CVector2D(rx, y), CVector2D(rw, rh), bg);
    mv->DrawRect(CVector2D(rx, y), CVector2D(3.0f, rh), locked ? COL_LOCKED : COL_GOLD);

    mv->DrawString(title, CVector2D(rx + 12, y + 8), locked ? COL_LOCKED : COL_WHITE, ALIGN_LEFT);
    if (yellowSub && yellowSub[0])
    {
        std::string sub = locked ? std::string("~s~LOCKED - rank up") : std::string(yellowSub);
        mv->DrawString(sub.c_str(), CVector2D(rx + 12, y + 28),
                       locked ? COL_LOCKED : COL_GOLD, ALIGN_LEFT);
    }

    if (!locked && onClick)
        AddHit(rx, y, rw, rh, std::move(onClick));

    y += rh + 6.0f;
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

// ---- screens ----

static void DrawMain()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~U.S. SECRET SERVICE", "~w~PROTECT - SERVE - DEFEND");

    auto* mv = MV();
    if (!mv) return;

    mv->DrawString("~y~CAREER COMMAND", CVector2D(PX + 12, PY + 70), COL_GOLD, ALIGN_LEFT);

    float y = PY + 92;

    // Page 0: items 1-3 + nav | Page 1: items 4-6 + nav
    if (g_MainPage == 0)
    {
        DrawMenuItem(y, false, "~y~1. VIEW PROFILE", "~y~Career details and rank",
                     !CanUseProfile(), []() { Menu::OpenProfile(); });

        DrawMenuItem(y, true, "~y~2. ACTIVE ASSIGNMENT", "~y~Current mission",
                     !CanUseAssignment(), []() { Menu::OpenAssignment(); });

        DrawMenuItem(y, false, "~y~3. RADIO AND DISPATCH", "~y~Alerts and updates",
                     !CanUseRadio(), []() { Menu::OpenRadio(); });

        DrawButton(PX + 12, y + 4, 100, 34, "~w~EXIT", CRGBA(50, 55, 75, 255), []() {
            Menu::Close();
        });
        DrawButton(PX + PW - 130, y + 4, 110, 34, "~w~NEXT >", COL_BTN_BLUE, []() {
            g_MainPage = 1;
        });
    }
    else
    {
        DrawMenuItem(y, false, "~y~4. DEPARTMENT SERVICES", "~y~Support tools",
                     !CanUseDept(), []() { Menu::OpenDeptServices(); });

        DrawMenuItem(y, true, "~y~5. RECRUITMENT", "~y~Join the Service",
                     false, []() { Menu::OpenRecruitment(); });

        DrawMenuItem(y, false, "~y~6. AGENT COMMANDS", "~y~Duty and options",
                     !CanUseAgentCmds(), []() { Menu::OpenAgentCommands(); });

        DrawButton(PX + 12, y + 4, 110, 34, "~w~< PREV", COL_BTN_BLUE, []() {
            g_MainPage = 0;
        });
        DrawButton(PX + PW - 120, y + 4, 100, 34, "~w~EXIT", CRGBA(50, 55, 75, 255), []() {
            Menu::Close();
        });
    }
}

static void DrawRecruitment()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~RECRUITMENT", "~y~RECRUITMENT CENTER");

    auto* mv = MV();
    if (!mv) return;

    // Portrait — agent.png fills this when provided
    float picX = PX + 14, picY = PY + 78, picW = 100, picH = 120;
    mv->DrawRect(CVector2D(picX - 2, picY - 2), CVector2D(picW + 4, picH + 4), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(20, 30, 55, 255));
    if (g_AgentOk && g_AgentSprite.m_pTexture)
        mv->DrawSprite(&g_AgentSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~PHOTO", CVector2D(picX + picW * 0.5f, picY + 50), COL_GOLD, ALIGN_CENTER);

    float tx = picX + picW + 12;
    DrawTextLine(tx, PY + 80, "~y~JOIN THE SERVICE", COL_GOLD);
    DrawTextLine(tx, PY + 105, "~w~Serve your country.", COL_WHITE);
    DrawTextLine(tx, PY + 125, "~w~Protect leaders.", COL_WHITE);
    DrawTextLine(tx, PY + 155, "~y~Requirements:", COL_GOLD);
    DrawTextLine(tx, PY + 175, "~w~18+ years", COL_MUTED);
    DrawTextLine(tx, PY + 193, "~w~Good conduct", COL_MUTED);
    DrawTextLine(tx, PY + 211, "~w~Clearance", COL_MUTED);

    float by = PY + PH - 58;
    if (Mod::m_IsAgent)
    {
        DrawTextLine(PX + 14, by - 24, "~g~Already an agent.", COL_GREEN);
        DrawButton(PX + 14, by, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
    }
    else
    {
        DrawButton(PX + 14, by, 140, 36, "~g~APPLY NOW", CRGBA(30, 140, 70, 255), []() {
            if (SecretServiceHQ::IsWaitingForRecruitChoice())
                SecretServiceHQ::AcceptRecruitment();
            else
                Mod::JoinAgency();
            Menu::ShowNotification("Welcome, Agent.");
            Menu::OpenMain();
        });
        DrawButton(PX + 170, by, 110, 36, "~w~CANCEL", CRGBA(50, 60, 90, 255), []() {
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

    float picX = PX + 14, picY = PY + 78, picW = 90, picH = 110;
    mv->DrawRect(CVector2D(picX - 2, picY - 2), CVector2D(picW + 4, picH + 4), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(20, 30, 55, 255));
    if (g_AgentOk && g_AgentSprite.m_pTexture)
        mv->DrawSprite(&g_AgentSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~PHOTO", CVector2D(picX + picW * 0.5f, picY + 45), COL_GOLD, ALIGN_CENTER);

    float tx = picX + picW + 12;
    if (!Mod::m_IsAgent)
    {
        DrawTextLine(tx, PY + 90, "~r~No profile.", COL_RED);
        DrawTextLine(tx, PY + 115, "~w~Enlist first.", COL_MUTED);
    }
    else
    {
        // Short lines so nothing overflows the small panel
        DrawTextLine(tx, PY + 80, ("~w~Name ~y~" + AgentProfile::m_AgentName).c_str(), COL_WHITE);
        DrawTextLine(tx, PY + 102, ("~w~Rank ~y~" + AgentProfile::GetRankName()).c_str(), COL_WHITE);
        DrawTextLine(tx, PY + 124, ("~w~ID ~y~USSS-" + std::to_string(1000 + AgentProfile::m_Reputation)).c_str(), COL_WHITE);
        DrawTextLine(tx, PY + 146, "~w~Dept ~y~Pres. Security", COL_WHITE);
        DrawTextLine(tx, PY + 168, Mod::m_Enabled ? "~w~Status ~g~ON DUTY" : "~w~Status ~w~OFF DUTY", COL_WHITE);
        DrawTextLine(tx, PY + 190, ("~w~Rep ~y~" + std::to_string(AgentProfile::m_Reputation)).c_str(), COL_WHITE);
    }

    DrawTextLine(PX + 14, PY + PH - 88, "~s~Integrity. Vigilance.", COL_MUTED);
    DrawButton(PX + 14, PY + PH - 58, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawAssignment()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~ACTIVE ASSIGNMENT", "~y~CURRENT OPERATION");

    auto* mv = MV();
    if (!mv) return;

    float picX = PX + 14, picY = PY + 78, picW = PW - 28, picH = 90;
    mv->DrawRect(CVector2D(picX - 2, picY - 2), CVector2D(picW + 4, picH + 4), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(20, 30, 55, 255));
    if (g_MissionOk && g_MissionSprite.m_pTexture)
        mv->DrawSprite(&g_MissionSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~MISSION PHOTO", CVector2D(picX + picW * 0.5f, picY + 35), COL_GOLD, ALIGN_CENTER);

    float ty = picY + picH + 14;
    if (!CanUseAssignment())
    {
        DrawTextLine(PX + 14, ty, "~r~Locked until Special Agent.", COL_RED);
    }
    else if (!Mod::m_Enabled)
    {
        DrawTextLine(PX + 14, ty, "~w~No active operation.", COL_WHITE);
        DrawTextLine(PX + 14, ty + 22, "~y~Go ON DUTY first.", COL_GOLD);
    }
    else
    {
        DrawTextLine(PX + 14, ty, "~w~Op: ~y~City Hall Watch", COL_WHITE);
        DrawTextLine(PX + 14, ty + 22, "~w~Loc: ~y~LS City Hall", COL_WHITE);
        DrawTextLine(PX + 14, ty + 44, "~w~Status: ~g~In Progress", COL_WHITE);
    }

    float by = PY + PH - 58;
    DrawButton(PX + 14, by, 100, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
    if (CanUseAssignment() && Mod::m_Enabled)
    {
        DrawButton(PX + 130, by, 140, 36, "~r~STAND DOWN", COL_RED, []() {
            Mod::ToggleDuty(false);
            Menu::ShowNotification("Standing down.");
        });
    }
}

static void DrawRadio()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~RADIO AND DISPATCH", "~y~DISPATCH CHANNEL");

    float y = PY + 80;
    if (!CanUseRadio())
    {
        DrawTextLine(PX + 14, y, "~r~Locked until Senior", COL_RED);
        DrawTextLine(PX + 14, y + 24, "~r~Special Agent.", COL_RED);
    }
    else
    {
        DrawTextLine(PX + 14, y, "~g~Channel open.", COL_GREEN);
        DrawTextLine(PX + 14, y + 28, "~s~All units maintain", COL_MUTED);
        DrawTextLine(PX + 14, y + 50, "~s~awareness.", COL_MUTED);
        DrawTextLine(PX + 14, y + 72, "~s~HQ secure.", COL_MUTED);
        DrawButton(PX + 14, y + 110, 160, 36, "~w~ACKNOWLEDGE", COL_BTN_BLUE, []() {
            Menu::ShowNotification("Copy that, Dispatch.");
        });
    }

    DrawButton(PX + 14, PY + PH - 58, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawDept()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~DEPARTMENT SERVICES", "~y~SERVICES AND SUPPORT");

    float y = PY + 78;
    if (!CanUseDept())
    {
        DrawTextLine(PX + 14, y, "~r~Locked until", COL_RED);
        DrawTextLine(PX + 14, y + 24, "~r~Supervisory SA.", COL_RED);
    }
    else
    {
        DrawMenuItem(y, false, "~w~Security Briefings", "~y~Latest updates",
                     false, []() { Menu::ShowNotification("Security briefings soon."); });
        DrawMenuItem(y, true, "~w~Training Programs", "~y~Improve skills",
                     false, []() { Menu::ShowNotification("Training soon."); });
        DrawMenuItem(y, false, "~w~Equipment Access", "~y~Authorized gear",
                     false, []() { Menu::ShowNotification("Equipment soon."); });
    }

    DrawButton(PX + 14, PY + PH - 58, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawAgentCmds()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~AGENT COMMANDS", "~y~DUTY AND OPTIONS");

    float y = PY + 80;
    if (!Mod::m_IsAgent)
    {
        DrawTextLine(PX + 14, y, "~r~Not an agent yet.", COL_RED);
    }
    else
    {
        if (Mod::m_Enabled)
            DrawMenuItem(y, false, "~r~GO OFF DUTY", "~y~Stand down",
                         false, []() { Mod::ToggleDuty(false); });
        else
            DrawMenuItem(y, false, "~g~GO ON DUTY", "~y~Report for duty",
                         false, []() { Mod::ToggleDuty(true); });

        DrawMenuItem(y, true, "~w~OPEN PROFILE", "~y~Career file",
                     false, []() { Menu::OpenProfile(); });

        DrawMenuItem(y, false, "~w~ABOUT", "~y~Mod credits",
                     false, []() { Mod::ShowCredits(); });
    }

    DrawButton(PX + 14, PY + PH - 58, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

void CustomUI::Init()
{
    g_ExtraTried = false;
    g_ExtraTexDelay = 2500;
    g_AgentOk = false;
    g_MissionOk = false;
    g_MainPage = 0;
    Log::Info("CustomUI::Init — compact right panel + rank gates");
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
    if (!MV()) return;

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

void CustomUI::Draw()
{
    if (!Menu::m_Visible) return;
    auto* mv = MV();
    if (!mv) return;

    mv->SetDrawWithFixedScale(true);

    // NO full-screen dim — user request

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
