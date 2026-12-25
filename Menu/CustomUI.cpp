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

struct RwTexture;

static const float PW = 360.0f;
static const float PH = 420.0f;
static const float PX = 560.0f;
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
static int g_MainPage = 0; // 0,1,2 — design-doc sections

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

static void DrawMenuItem(float& y, bool alt, const char* title, const char* yellowSub,
                         bool locked, const char* lockRank, std::function<void()> onClick)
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

    if (locked)
    {
        std::string sub = std::string("~s~Need ") + (lockRank ? lockRank : "higher rank");
        mv->DrawString(sub.c_str(), CVector2D(rx + 12, y + 28), COL_LOCKED, ALIGN_LEFT);
    }
    else if (yellowSub && yellowSub[0])
    {
        mv->DrawString(yellowSub, CVector2D(rx + 12, y + 28), COL_GOLD, ALIGN_LEFT);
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

static void LockedNotify(SSFeature f)
{
    std::string msg = std::string("Requires ") + RankAccess::RequiredRankName(f);
    Menu::ShowNotification(msg);
}

// ---- MAIN: design-doc sections across 3 pages ----
// Page 0: Profile, Career, Assignments, Active
// Page 1: Team, Vehicles, VIP, Intelligence
// Page 2: Stats, Radio, Settings, HQ + Recruitment/Duty

static void DrawMain()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~U.S. SECRET SERVICE", "~w~PROTECT - SERVE - DEFEND");

    auto* mv = MV();
    if (!mv) return;

    mv->DrawString("~y~CAREER COMMAND", CVector2D(PX + 12, PY + 70), COL_GOLD, ALIGN_LEFT);

    float y = PY + 92;

    if (g_MainPage == 0)
    {
        bool p = RankAccess::Can(SSFeature::AgentProfile);
        DrawMenuItem(y, false, "~y~1. AGENT PROFILE", "~y~Name rank and ID",
                     !p, RankAccess::RequiredRankName(SSFeature::AgentProfile),
                     []() { Menu::OpenProfile(); });

        bool a = RankAccess::Can(SSFeature::AvailableAssignments);
        DrawMenuItem(y, true, "~y~2. ASSIGNMENTS", "~y~Available missions",
                     !a, RankAccess::RequiredRankName(SSFeature::AvailableAssignments),
                     []() { Menu::OpenAssignment(); });

        bool act = RankAccess::Can(SSFeature::ActiveAssignment);
        DrawMenuItem(y, false, "~y~3. ACTIVE ASSIGNMENT", "~y~Current operation",
                     !act, RankAccess::RequiredRankName(SSFeature::ActiveAssignment),
                     []() { Menu::OpenAssignment(); });

        DrawButton(PX + 12, y + 4, 100, 34, "~w~EXIT", CRGBA(50, 55, 75, 255), []() { Menu::Close(); });
        DrawButton(PX + PW - 130, y + 4, 110, 34, "~w~NEXT >", COL_BTN_BLUE, []() { g_MainPage = 1; });
    }
    else if (g_MainPage == 1)
    {
        bool team = RankAccess::Can(SSFeature::SecurityTeam);
        DrawMenuItem(y, false, "~y~4. SECURITY TEAM", "~y~Bodyguards and commands",
                     !team, RankAccess::RequiredRankName(SSFeature::SecurityTeam),
                     []() { Menu::ShowNotification("Security Team — coming soon"); });

        bool veh = RankAccess::Can(SSFeature::VehicleManagement);
        DrawMenuItem(y, true, "~y~5. VEHICLES", "~y~Garage and convoy",
                     !veh, RankAccess::RequiredRankName(SSFeature::VehicleManagement),
                     []() { Menu::ShowNotification("Vehicle Management — coming soon"); });

        bool vip = RankAccess::Can(SSFeature::VipEscort);
        DrawMenuItem(y, false, "~y~6. VIP PROTECTION", "~y~Escort and motorcade",
                     !vip, RankAccess::RequiredRankName(SSFeature::VipEscort),
                     []() { Menu::ShowNotification("VIP Protection — coming soon"); });

        DrawButton(PX + 12, y + 4, 110, 34, "~w~< PREV", COL_BTN_BLUE, []() { g_MainPage = 0; });
        DrawButton(PX + PW - 130, y + 4, 110, 34, "~w~NEXT >", COL_BTN_BLUE, []() { g_MainPage = 2; });
    }
    else
    {
        bool radio = RankAccess::Can(SSFeature::RadioDispatch);
        DrawMenuItem(y, false, "~y~7. RADIO DISPATCH", "~y~Alerts and orders",
                     !radio, RankAccess::RequiredRankName(SSFeature::RadioDispatch),
                     []() { Menu::OpenRadio(); });

        bool intel = RankAccess::Can(SSFeature::Intelligence);
        DrawMenuItem(y, true, "~y~8. INTELLIGENCE", "~y~Briefings and intel",
                     !intel, RankAccess::RequiredRankName(SSFeature::Intelligence),
                     []() { Menu::ShowNotification("Intelligence — coming soon"); });

        // Duty always for agents; Recruitment for civilians
        if (RankAccess::IsAgent())
        {
            bool duty = RankAccess::Can(SSFeature::DutyToggle);
            DrawMenuItem(y, false, "~y~9. AGENT COMMANDS", "~y~Duty and options",
                         !duty, RankAccess::RequiredRankName(SSFeature::DutyToggle),
                         []() { Menu::OpenAgentCommands(); });
        }
        else
        {
            DrawMenuItem(y, false, "~y~9. RECRUITMENT", "~y~Join the Service",
                         false, "",
                         []() { Menu::OpenRecruitment(); });
        }

        DrawButton(PX + 12, y + 4, 110, 34, "~w~< PREV", COL_BTN_BLUE, []() { g_MainPage = 1; });
        DrawButton(PX + PW - 120, y + 4, 100, 34, "~w~EXIT", CRGBA(50, 55, 75, 255), []() { Menu::Close(); });
    }
}

static void DrawRecruitment()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~RECRUITMENT", "~y~RECRUITMENT CENTER");

    auto* mv = MV();
    if (!mv) return;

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
    DrawTextLine(tx, PY + 155, "~y~Start rank:", COL_GOLD);
    DrawTextLine(tx, PY + 175, "~w~Junior Agent", COL_MUTED);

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
            Menu::ShowNotification("Welcome, Junior Agent.");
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
    if (!RankAccess::Can(SSFeature::AgentProfile))
    {
        DrawTextLine(tx, PY + 90, "~r~No profile.", COL_RED);
        DrawTextLine(tx, PY + 115, "~w~Enlist first.", COL_MUTED);
    }
    else
    {
        DrawTextLine(tx, PY + 80, ("~w~Name ~y~" + AgentProfile::m_AgentName).c_str(), COL_WHITE);
        DrawTextLine(tx, PY + 102, ("~w~Rank ~y~" + AgentProfile::GetRankName()).c_str(), COL_WHITE);
        DrawTextLine(tx, PY + 124, ("~w~ID ~y~USSS-" + std::to_string(1000 + AgentProfile::m_Reputation)).c_str(), COL_WHITE);
        DrawTextLine(tx, PY + 146, "~w~Dept ~y~Pres. Security", COL_WHITE);
        DrawTextLine(tx, PY + 168, Mod::m_Enabled ? "~w~Status ~g~ON DUTY" : "~w~Status ~w~OFF DUTY", COL_WHITE);
        DrawTextLine(tx, PY + 190, ("~w~Rep ~y~" + std::to_string(AgentProfile::m_Reputation)).c_str(), COL_WHITE);
        DrawTextLine(tx, PY + 212, ("~w~Jobs ~y~" + std::to_string(AgentProfile::m_TotalAssignments)).c_str(), COL_WHITE);
    }

    DrawTextLine(PX + 14, PY + PH - 88, "~s~Integrity. Vigilance.", COL_MUTED);
    DrawButton(PX + 14, PY + PH - 58, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawAssignment()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~ASSIGNMENTS", "~y~OPERATIONS");

    auto* mv = MV();
    if (!mv) return;

    float picX = PX + 14, picY = PY + 78, picW = PW - 28, picH = 80;
    mv->DrawRect(CVector2D(picX - 2, picY - 2), CVector2D(picW + 4, picH + 4), COL_GOLD);
    mv->DrawRect(CVector2D(picX, picY), CVector2D(picW, picH), CRGBA(20, 30, 55, 255));
    if (g_MissionOk && g_MissionSprite.m_pTexture)
        mv->DrawSprite(&g_MissionSprite, CVector2D(picX, picY), CVector2D(picW, picH));
    else
        mv->DrawString("~y~MISSION PHOTO", CVector2D(picX + picW * 0.5f, picY + 30), COL_GOLD, ALIGN_CENTER);

    float ty = picY + picH + 12;

    if (!RankAccess::Can(SSFeature::BasicAssignments))
    {
        DrawTextLine(PX + 14, ty, "~r~Join as Junior Agent", COL_RED);
        DrawTextLine(PX + 14, ty + 22, "~r~to receive jobs.", COL_RED);
    }
    else if (!RankAccess::Can(SSFeature::ActiveAssignment))
    {
        // Junior: only basic patrol mentioned
        DrawTextLine(PX + 14, ty, "~y~Junior unlock:", COL_GOLD);
        DrawTextLine(PX + 14, ty + 22, "~w~Security Patrol only", COL_WHITE);
        DrawTextLine(PX + 14, ty + 44, "~s~More jobs at Special Agent", COL_MUTED);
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
    if (RankAccess::Can(SSFeature::DutyToggle) && Mod::m_Enabled)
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
    DrawHeader("~y~RADIO DISPATCH", "~y~COMMUNICATIONS");

    float y = PY + 80;
    if (!RankAccess::Can(SSFeature::RadioDispatch))
    {
        DrawTextLine(PX + 14, y, "~r~Locked", COL_RED);
        DrawTextLine(PX + 14, y + 24,
            (std::string("~s~Need ") + RankAccess::RequiredRankName(SSFeature::RadioDispatch)).c_str(),
            COL_MUTED);
    }
    else
    {
        DrawTextLine(PX + 14, y, "~g~Channel open.", COL_GREEN);
        DrawTextLine(PX + 14, y + 28, "~s~Dispatch online.", COL_MUTED);
        DrawTextLine(PX + 14, y + 50, "~s~HQ secure.", COL_MUTED);
        DrawButton(PX + 14, y + 90, 160, 36, "~w~ACKNOWLEDGE", COL_BTN_BLUE, []() {
            Menu::ShowNotification("Copy that, Dispatch.");
        });
    }

    DrawButton(PX + 14, PY + PH - 58, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawDept()
{
    // Maps to Vehicle / Team style support — rank gated
    ClearHits();
    DrawFrame();
    DrawHeader("~y~DEPARTMENT SERVICES", "~y~SUPPORT");

    float y = PY + 78;
    if (!RankAccess::Can(SSFeature::VehicleManagement))
    {
        DrawTextLine(PX + 14, y, "~r~Locked", COL_RED);
        DrawTextLine(PX + 14, y + 24,
            (std::string("~s~Need ") + RankAccess::RequiredRankName(SSFeature::VehicleManagement)).c_str(),
            COL_MUTED);
    }
    else
    {
        DrawMenuItem(y, false, "~w~Security Briefings", "~y~Latest updates",
                     false, "", []() { Menu::ShowNotification("Briefings — soon"); });
        DrawMenuItem(y, true, "~w~Equipment", "~y~Authorized gear",
                     false, "", []() { Menu::ShowNotification("Equipment — soon"); });
        DrawMenuItem(y, false, "~w~Transport", "~y~Official vehicles",
                     !RankAccess::Can(SSFeature::FullFleet),
                     RankAccess::RequiredRankName(SSFeature::FullFleet),
                     []() { Menu::ShowNotification("Transport — soon"); });
    }

    DrawButton(PX + 14, PY + PH - 58, 120, 36, "~w~BACK", COL_BTN_BLUE, []() { Menu::OpenMain(); });
}

static void DrawAgentCmds()
{
    ClearHits();
    DrawFrame();
    DrawHeader("~y~AGENT COMMANDS", "~y~DUTY AND OPTIONS");

    float y = PY + 80;
    if (!RankAccess::Can(SSFeature::DutyToggle))
    {
        DrawTextLine(PX + 14, y, "~r~Not an agent yet.", COL_RED);
    }
    else
    {
        if (Mod::m_Enabled)
            DrawMenuItem(y, false, "~r~GO OFF DUTY", "~y~Stand down",
                         false, "", []() { Mod::ToggleDuty(false); });
        else
            DrawMenuItem(y, false, "~g~GO ON DUTY", "~y~Report for duty",
                         false, "", []() { Mod::ToggleDuty(true); });

        DrawMenuItem(y, true, "~w~OPEN PROFILE", "~y~Career file",
                     false, "", []() { Menu::OpenProfile(); });

        DrawMenuItem(y, false, "~w~ABOUT", "~y~Mod credits",
                     false, "", []() { Mod::ShowCredits(); });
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
    Log::Info("CustomUI::Init — design-doc rank locks active");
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
