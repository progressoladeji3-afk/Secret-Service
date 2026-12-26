// All menus are real MenuVSL windows: MenuVSL draws them and handles the touch.
#include "Menu.h"
#include "../Mod.h"
#include "../AgentProfile.h"
#include "../SecretServiceHQ.h"
#include "../Utils/Log.h"
#include "../Utils/Branding.h"
#include "../Utils/RankAccess.h"

#include "menuvsl/IMenuVSL.h"

#include <functional>
#include <string>

MenuState Menu::m_State = MenuState::Closed;
bool Menu::m_Visible = false;
std::string Menu::m_NotificationText;
int Menu::m_NotificationTimer = 0;

static IWindow* g_Window = nullptr;
static int g_MainPage = 0;

static const CRGBA WHITE(255, 255, 255);
static const CRGBA GOLD(255, 200, 40);
static const CRGBA MUTED(170, 185, 210);
static const CRGBA LOCKED(120, 125, 140);
static const CRGBA GREEN(80, 200, 100);
static const CRGBA RED(220, 100, 100);

static IMenuVSL* MV() { return reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL()); }

static void KillWindow()
{
    if (g_Window)
    {
        g_Window->SetToBeRemoved();
        g_Window = nullptr;
    }
}

// Replaces the current window with an empty one.
static IWindow* NewWindow(MenuState state, const char* title)
{
    IMenuVSL* mv = MV();
    if (!mv)
    {
        Log::Error("Menu: MenuVSL is required");
        return nullptr;
    }

    KillWindow();
    IWindow* win = mv->AddWindow();
    if (!win) return nullptr;

    win->m_Title = title;
    win->m_Width = 460.0f;
    win->m_Position = CVector2D(300, 40);
    win->m_TitleBackgroundColor = CRGBA(12, 28, 72, 255);
    win->m_ItemBackgroundColor = CRGBA(8, 14, 32, 220);
    win->m_MaxItemsPerPage = 9;
    // We add our own Back buttons so the menu state always stays in step.
    win->m_ShowBackButton = false;

    g_Window = win;
    Menu::m_State = state;
    Menu::m_Visible = true;
    return win;
}

static void Line(IWindow* win, const std::string& text, CRGBA color)
{
    win->AddText(text, color);
}

static void Button(IWindow* win, const std::string& text, CRGBA color, std::function<void()> fn)
{
    IItem* item = win->AddButton(text, color);
    if (item) item->onClick = std::move(fn);
}

// A button that shows the required rank instead when the feature is locked.
static void Feature(IWindow* win, const std::string& text, SSFeature f, std::function<void()> fn)
{
    if (RankAccess::Can(f))
    {
        Button(win, text, WHITE, std::move(fn));
        return;
    }
    const char* rank = RankAccess::RequiredRankName(f);
    Button(win, text + "  [LOCKED]", LOCKED, [rank]() {
        Menu::ShowNotification(std::string("Requires ") + (rank ? rank : "a higher rank"));
    });
}

static void BackButton(IWindow* win)
{
    Button(win, "BACK", MUTED, []() { Menu::OpenMain(); });
}

static void ShowMainPage()
{
    IWindow* win = NewWindow(MenuState::Main, "U.S. SECRET SERVICE");
    if (!win) return;

    if (g_MainPage == 0)
    {
        Line(win, RankAccess::IsAgent() ? "Rank: " + AgentProfile::GetRankName() : "Civilian", GOLD);
        Feature(win, "1. VIEW PROFILE", SSFeature::AgentProfile, []() { Menu::OpenProfile(); });
        if (RankAccess::IsAgent())
        {
            Feature(win, Mod::m_Enabled ? "2. GO OFF DUTY" : "2. GO ON DUTY", SSFeature::DutyToggle, []() {
                Mod::ToggleDuty(!Mod::m_Enabled);
                ShowMainPage();
            });
        }
        else
        {
            Button(win, "2. RECRUITMENT", WHITE, []() { Menu::OpenRecruitment(); });
        }
        Feature(win, "3. SECURITY PATROL", SSFeature::BasicAssignments, []() { Menu::OpenAssignment(); });
        Feature(win, "4. ASSIGNMENTS", SSFeature::AvailableAssignments, []() { Menu::OpenAssignment(); });
        Feature(win, "5. ACTIVE ASSIGNMENT", SSFeature::ActiveAssignment, []() { Menu::OpenAssignment(); });
        Button(win, "NEXT >", GOLD, []() { g_MainPage = 1; ShowMainPage(); });
    }
    else
    {
        Feature(win, "6. VIP PROTECTION", SSFeature::VipEscort, []() { Menu::ShowNotification("VIP Protection - soon"); });
        Feature(win, "7. SECURITY TEAM", SSFeature::SecurityTeam, []() { Menu::ShowNotification("Security Team - soon"); });
        Feature(win, "8. DEPT. SERVICES", SSFeature::VehicleManagement, []() { Menu::OpenDeptServices(); });
        Feature(win, "9. RADIO DISPATCH", SSFeature::RadioDispatch, []() { Menu::OpenRadio(); });
        Button(win, "10. AGENT COMMANDS", WHITE, []() { Menu::OpenAgentCommands(); });
        Button(win, "< PREV", GOLD, []() { g_MainPage = 0; ShowMainPage(); });
    }
    Button(win, "EXIT", MUTED, []() { Menu::Close(); });
}

void Menu::Init()
{
    Log::Info("Menu::Init() - MenuVSL windows");
    m_State = MenuState::Closed;
    m_Visible = false;
    g_Window = nullptr;
    g_MainPage = 0;
}

void Menu::Update(int dt)
{
    if (m_NotificationTimer > 0)
    {
        m_NotificationTimer -= dt;
        if (m_NotificationTimer <= 0)
            m_NotificationText.clear();
    }
}

void Menu::Draw()
{
}

void Menu::CloseActiveWindow()
{
    KillWindow();
    m_Visible = false;
    m_State = MenuState::Closed;
    Branding::UnlockFloatingLogo();
}

void Menu::Close()
{
    CloseActiveWindow();
}

void Menu::ShowNotification(const std::string& text, int durationMs)
{
    m_NotificationText = text;
    m_NotificationTimer = durationMs;
    Log::Info("Notify: " + text);

    IMenuVSL* mv = MV();
    if (mv)
        mv->ShowPopup("U.S. SECRET SERVICE", text, CVector2D(180, 90), durationMs);
}

void Menu::OpenMain()
{
    g_MainPage = 0;
    ShowMainPage();
}

void Menu::OpenRecruitment()
{
    // Already signed up - never open recruitment again
    if (Mod::m_IsAgent)
    {
        OpenMain();
        return;
    }

    IWindow* win = NewWindow(MenuState::Recruitment, "RECRUITMENT CENTER");
    if (!win) return;

    Line(win, "JOIN THE SERVICE", GOLD);
    Line(win, "Serve your country. Protect leaders.", WHITE);
    Line(win, "Requirements: age 18+, good conduct, clearance", MUTED);
    Line(win, "Start: Junior Agent", WHITE);
    Button(win, "APPLY NOW", GREEN, []() {
        if (SecretServiceHQ::IsWaitingForRecruitChoice()) SecretServiceHQ::AcceptRecruitment();
        else Mod::JoinAgency();
        Menu::OpenMain();
    });
    Button(win, "CANCEL", MUTED, []() {
        if (SecretServiceHQ::IsWaitingForRecruitChoice())
        {
            SecretServiceHQ::DeclineRecruitment();
            Menu::Close();
        }
        else
        {
            Menu::OpenMain();
        }
    });
}

void Menu::OpenProfile()
{
    IWindow* win = NewWindow(MenuState::Profile, "CAREER PROFILE");
    if (!win) return;

    if (!RankAccess::Can(SSFeature::AgentProfile))
    {
        Line(win, "No profile yet. Enlist first.", RED);
    }
    else
    {
        Line(win, "Name: " + AgentProfile::m_AgentName, WHITE);
        Line(win, "Rank: " + AgentProfile::GetRankName(), WHITE);
        Line(win, "ID: USSS-" + std::to_string(1000 + AgentProfile::m_Reputation), WHITE);
        Line(win, "Dept: Presidential Security", WHITE);
        Line(win, Mod::m_Enabled ? "Status: ON DUTY" : "Status: OFF DUTY", Mod::m_Enabled ? GREEN : WHITE);
        Line(win, "Reputation: " + std::to_string(AgentProfile::m_Reputation), WHITE);
    }
    BackButton(win);
}

void Menu::OpenAssignment()
{
    IWindow* win = NewWindow(MenuState::Assignment, "ACTIVE ASSIGNMENT");
    if (!win) return;

    if (!RankAccess::Can(SSFeature::BasicAssignments))
    {
        Line(win, "Join as Junior Agent first.", RED);
    }
    else if (!RankAccess::Can(SSFeature::ActiveAssignment))
    {
        Line(win, "Junior: Security Patrol only", GOLD);
        Line(win, "More jobs at Special Agent", WHITE);
    }
    else if (!Mod::m_Enabled)
    {
        Line(win, "No active operation.", WHITE);
        Line(win, "Go ON DUTY first.", GOLD);
    }
    else
    {
        Line(win, "Op: City Hall Watch", WHITE);
        Line(win, "Loc: LS City Hall", WHITE);
        Line(win, "Status: In Progress", GREEN);
    }
    BackButton(win);
}

void Menu::OpenRadio()
{
    IWindow* win = NewWindow(MenuState::Radio, "RADIO DISPATCH");
    if (!win) return;

    if (!RankAccess::Can(SSFeature::RadioDispatch))
    {
        Line(win, "Locked for your rank.", RED);
    }
    else
    {
        Line(win, "Channel open. Dispatch online.", GREEN);
        Button(win, "ACKNOWLEDGE", WHITE, []() { Menu::ShowNotification("Copy that, Dispatch."); });
    }
    BackButton(win);
}

void Menu::OpenDeptServices()
{
    IWindow* win = NewWindow(MenuState::DeptServices, "DEPARTMENT SERVICES");
    if (!win) return;

    if (!RankAccess::Can(SSFeature::VehicleManagement))
    {
        Line(win, "Locked for your rank.", RED);
    }
    else
    {
        Button(win, "Security Briefings", WHITE, []() { Menu::ShowNotification("Briefings - soon"); });
        Button(win, "Training Programs", WHITE, []() { Menu::ShowNotification("Training - soon"); });
        Button(win, "Equipment Access", WHITE, []() { Menu::ShowNotification("Equipment - soon"); });
        Button(win, "Special Transport", WHITE, []() { Menu::ShowNotification("Transport - soon"); });
        Button(win, "Emergency Support", WHITE, []() { Menu::ShowNotification("Emergency - soon"); });
    }
    BackButton(win);
}

void Menu::OpenAgentCommands()
{
    IWindow* win = NewWindow(MenuState::AgentCommands, "AGENT COMMANDS");
    if (!win) return;

    if (!RankAccess::Can(SSFeature::DutyToggle))
    {
        Line(win, "Not an agent yet.", RED);
    }
    else
    {
        Button(win, Mod::m_Enabled ? "GO OFF DUTY" : "GO ON DUTY", GOLD, []() {
            Mod::ToggleDuty(!Mod::m_Enabled);
            Menu::OpenAgentCommands();
        });
        Button(win, "OPEN PROFILE", WHITE, []() { Menu::OpenProfile(); });
        Button(win, "ABOUT", WHITE, []() { Mod::ShowCredits(); });
    }
    BackButton(win);
}
