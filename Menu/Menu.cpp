#include "Menu.h"
#include "../Mod.h"
#include "../AgentProfile.h"
#include "../SecretServiceHQ.h"
#include "../Utils/Log.h"
#include "../Utils/Branding.h"
#include "../Utils/CleoFunctions.h"

#include "menuvsl/IMenuVSL.h"

MenuState Menu::m_State = MenuState::Closed;
bool Menu::m_Visible = false;
std::string Menu::m_NotificationText;
int Menu::m_NotificationTimer = 0;

static IWindow* g_ActiveWindow = nullptr;

// Navy + gold chrome (matches mockup)
static void StyleWindow(IWindow* win, const char* title, float y = 90.0f)
{
    win->m_Title = title;
    win->m_Width = 500.0f;
    win->m_Position = CVector2D(150, y);
    win->m_TitleBackgroundColor = CRGBA(8, 22, 60, 255);
    win->m_ItemBackgroundColor = CRGBA(10, 20, 45, 220);
    win->m_MaxItemsPerPage = 12;
}

static IMenuVSL* MV()
{
    return reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
}

static void KillWindow()
{
    if (g_ActiveWindow)
    {
        g_ActiveWindow->SetToBeRemoved();
        g_ActiveWindow = nullptr;
    }
}

void Menu::Init()
{
    Log::Info("Menu::Init() — Career Command UI (mockup layout)");
    m_State = MenuState::Closed;
    m_Visible = false;
    g_ActiveWindow = nullptr;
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

void Menu::Draw() {}

void Menu::CloseActiveWindow()
{
    KillWindow();
    m_Visible = false;
    m_State = MenuState::Closed;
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
    if (auto* mv = MV())
        mv->ShowPopup("U.S. SECRET SERVICE", text, CVector2D(180, 90), durationMs);
}

// ---------------------------------------------------------------------------
//  CAREER COMMAND  (main hub — 6 options from mockup)
// ---------------------------------------------------------------------------
void Menu::OpenMain()
{
    auto* mv = MV();
    if (!mv)
    {
        Log::Error("OpenMain: MenuVSL missing");
        CleoFunctions::SHOW_TEXT_BOX("SS_MENU");
        return;
    }

    KillWindow();

    IWindow* win = mv->AddWindow();
    g_ActiveWindow = win;
    m_State = MenuState::Main;
    m_Visible = true;

    StyleWindow(win, "U.S. SECRET SERVICE", 70.0f);
    win->m_ShowBackButton = false;

    win->AddText("~y~PROTECT  ·  SERVE  ·  DEFEND", CRGBA(255, 200, 40));
    win->AddText("~w~CAREER COMMAND", CRGBA(255, 255, 255));

    if (Mod::m_IsAgent)
    {
        win->AddText("~g~Agent online  ·  " + AgentProfile::GetRankName(), CRGBA(180, 220, 180));
    }
    else
    {
        win->AddText("~r~Civilian  ·  enlist at City Hall or Recruitment", CRGBA(220, 160, 160));
    }

    // 1. VIEW PROFILE
    auto* p1 = win->AddButton("~y~1. VIEW PROFILE", CRGBA(255, 215, 0));
    p1->onClick = [win]() {
        KillWindow();
        Menu::OpenProfile();
    };
    win->AddText("~s~  Career details and current rank", CRGBA(150, 160, 180));

    // 2. ACTIVE ASSIGNMENT
    auto* p2 = win->AddButton("~y~2. ACTIVE ASSIGNMENT", CRGBA(255, 215, 0));
    p2->onClick = [win]() {
        KillWindow();
        Menu::OpenAssignment();
    };
    win->AddText("~s~  Current mission or operation", CRGBA(150, 160, 180));

    // 3. RADIO & DISPATCH
    auto* p3 = win->AddButton("~y~3. RADIO & DISPATCH", CRGBA(255, 215, 0));
    p3->onClick = [win]() {
        KillWindow();
        Menu::OpenRadio();
    };
    win->AddText("~s~  Dispatch updates and alerts", CRGBA(150, 160, 180));

    // 4. DEPARTMENT SERVICES
    auto* p4 = win->AddButton("~y~4. DEPARTMENT SERVICES", CRGBA(255, 215, 0));
    p4->onClick = [win]() {
        KillWindow();
        Menu::OpenDeptServices();
    };
    win->AddText("~s~  Special services and support tools", CRGBA(150, 160, 180));

    // 5. RECRUITMENT
    auto* p5 = win->AddButton("~y~5. RECRUITMENT", CRGBA(255, 215, 0));
    p5->onClick = [win]() {
        KillWindow();
        Menu::OpenRecruitment();
    };
    win->AddText("~s~  Join the U.S. Secret Service", CRGBA(150, 160, 180));

    // 6. AGENT COMMANDS
    auto* p6 = win->AddButton("~y~6. AGENT COMMANDS", CRGBA(255, 215, 0));
    p6->onClick = [win]() {
        KillWindow();
        Menu::OpenAgentCommands();
    };
    win->AddText("~s~  Manage your agent options", CRGBA(150, 160, 180));

    auto* exitBtn = win->AddButton("~w~X  EXIT", CRGBA(160, 165, 180));
    exitBtn->m_DrawTextAtCenter = true;
    exitBtn->onClick = [win]() {
        KillWindow();
        Menu::m_Visible = false;
        Menu::m_State = MenuState::Closed;
    };

    Log::Info("Menu::OpenMain — CAREER COMMAND");
}

// ---------------------------------------------------------------------------
//  RECRUITMENT CENTER
// ---------------------------------------------------------------------------
void Menu::OpenRecruitment()
{
    auto* mv = MV();
    if (!mv)
    {
        CleoFunctions::SHOW_TEXT_BOX("SS_WEL");
        return;
    }

    KillWindow();

    IWindow* win = mv->AddWindow();
    g_ActiveWindow = win;
    m_State = MenuState::Recruitment;
    m_Visible = true;

    StyleWindow(win, "U.S. SECRET SERVICE", 100.0f);
    win->m_ShowBackButton = false;

    win->AddText("~y~RECRUITMENT CENTER", CRGBA(255, 200, 40));
    win->AddText("~w~JOIN THE U.S. SECRET SERVICE", CRGBA(255, 255, 255));
    win->AddText("~w~Serve your country. Protect leaders.", CRGBA(200, 210, 230));
    win->AddText("~w~Uphold the highest standards.", CRGBA(200, 210, 230));

    win->AddText("~y~Requirements:", CRGBA(255, 215, 0));
    win->AddText("~w~· Minimum age: 18+ years", CRGBA(210, 215, 230));
    win->AddText("~w~· Good conduct record", CRGBA(210, 215, 230));
    win->AddText("~w~· Security clearance", CRGBA(210, 215, 230));

    if (Mod::m_IsAgent)
    {
        win->AddText("~g~You are already an agent.", CRGBA(80, 200, 100));
        auto* back = win->AddButton("~w~BACK", CRGBA(180, 190, 210));
        back->m_DrawTextAtCenter = true;
        back->onClick = [win]() {
            KillWindow();
            Menu::OpenMain();
        };
    }
    else
    {
        auto* apply = win->AddButton("~g~APPLY NOW", CRGBA(40, 180, 90));
        apply->m_DrawTextAtCenter = true;
        apply->onClick = [win]() {
            KillWindow();
            Menu::m_Visible = false;
            Menu::m_State = MenuState::Closed;
            // HQ path or direct join
            if (SecretServiceHQ::IsWaitingForRecruitChoice())
                SecretServiceHQ::AcceptRecruitment();
            else
                Mod::JoinAgency();
            Menu::ShowNotification("Welcome to the Secret Service, Agent.");
        };

        auto* cancel = win->AddButton("~w~CANCEL", CRGBA(100, 120, 160));
        cancel->m_DrawTextAtCenter = true;
        cancel->onClick = [win]() {
            KillWindow();
            if (SecretServiceHQ::IsWaitingForRecruitChoice())
            {
                Menu::m_Visible = false;
                Menu::m_State = MenuState::Closed;
                SecretServiceHQ::DeclineRecruitment();
            }
            else
            {
                Menu::OpenMain();
            }
        };
    }

    Log::Info("Menu::OpenRecruitment — RECRUITMENT CENTER");
}

// ---------------------------------------------------------------------------
//  CAREER PROFILE
// ---------------------------------------------------------------------------
void Menu::OpenProfile()
{
    auto* mv = MV();
    if (!mv) return;

    KillWindow();

    IWindow* win = mv->AddWindow();
    g_ActiveWindow = win;
    m_State = MenuState::Profile;
    m_Visible = true;

    StyleWindow(win, "CAREER PROFILE", 100.0f);
    win->m_ShowBackButton = true;

    win->AddText("~y~AGENT INFORMATION", CRGBA(255, 200, 40));

    if (!Mod::m_IsAgent)
    {
        win->AddText("~r~No active profile.", CRGBA(220, 120, 120));
        win->AddText("~w~Enlist via Recruitment first.", CRGBA(200, 210, 230));
    }
    else
    {
        win->AddText("~w~Name:  ~y~" + AgentProfile::m_AgentName, CRGBA(255, 255, 255));
        win->AddText("~w~Rank:  ~y~" + AgentProfile::GetRankName(), CRGBA(255, 255, 255));
        win->AddText("~w~ID:  ~y~USSS-" + std::to_string(1000 + AgentProfile::m_Reputation), CRGBA(255, 255, 255));
        win->AddText("~w~Department:  ~y~Presidential Security", CRGBA(255, 255, 255));

        std::string status = Mod::m_Enabled ? "~g~Active (ON DUTY)" : "~w~Active (OFF DUTY)";
        win->AddText("~w~Status:  " + status, CRGBA(255, 255, 255));

        win->AddText("~w~Reputation:  ~y~" + std::to_string(AgentProfile::m_Reputation), CRGBA(230, 230, 240));
        win->AddText("~w~Protections:  ~y~" + std::to_string(AgentProfile::m_SuccessfulProtections), CRGBA(230, 230, 240));
        win->AddText("~w~Assignments:  ~y~" + std::to_string(AgentProfile::m_TotalAssignments), CRGBA(230, 230, 240));

        win->AddText("~s~Integrity. Vigilance. Excellence.", CRGBA(180, 190, 210));
    }

    auto* back = win->AddButton("~w~B  BACK", CRGBA(180, 190, 210));
    back->m_DrawTextAtCenter = true;
    back->onClick = [win]() {
        KillWindow();
        Menu::OpenMain();
    };

    Log::Info("Menu::OpenProfile — CAREER PROFILE");
}

// ---------------------------------------------------------------------------
//  ACTIVE ASSIGNMENT
// ---------------------------------------------------------------------------
void Menu::OpenAssignment()
{
    auto* mv = MV();
    if (!mv) return;

    KillWindow();

    IWindow* win = mv->AddWindow();
    g_ActiveWindow = win;
    m_State = MenuState::Assignment;
    m_Visible = true;

    StyleWindow(win, "ACTIVE ASSIGNMENT", 100.0f);
    win->m_ShowBackButton = true;

    win->AddText("~y~CURRENT OPERATION", CRGBA(255, 200, 40));

    if (!Mod::m_IsAgent)
    {
        win->AddText("~r~Agents only.", CRGBA(220, 120, 120));
        win->AddText("~w~Join the Service to receive missions.", CRGBA(200, 210, 230));
    }
    else if (!Mod::m_Enabled)
    {
        win->AddText("~w~No active operation.", CRGBA(220, 220, 230));
        win->AddText("~w~Go ON DUTY from Agent Commands.", CRGBA(180, 190, 210));
        win->AddText("~s~Missions system — coming online soon.", CRGBA(140, 150, 170));
    }
    else
    {
        // Placeholder operation matching mockup flavour until mission system lands
        win->AddText("~w~Operation:  ~y~City Hall Watch", CRGBA(255, 255, 255));
        win->AddText("~w~Location:  ~y~Los Santos City Hall", CRGBA(255, 255, 255));
        win->AddText("~w~Objective:  ~y~Stand ready at HQ", CRGBA(255, 255, 255));
        win->AddText("~w~Status:  ~g~In Progress", CRGBA(255, 255, 255));
        win->AddText("~s~Full mission board — next update.", CRGBA(140, 150, 170));
    }

    auto* mapBtn = win->AddButton("~b~VIEW MAP (HQ)", CRGBA(80, 140, 220));
    mapBtn->m_DrawTextAtCenter = true;
    mapBtn->onClick = [win]() {
        Menu::ShowNotification("HQ marked on your map — LS City Hall.");
    };

    auto* abortBtn = win->AddButton("~r~ABORT / STAND DOWN", CRGBA(200, 70, 70));
    abortBtn->m_DrawTextAtCenter = true;
    abortBtn->onClick = [win]() {
        if (Mod::m_Enabled)
            Mod::ToggleDuty(false);
        Menu::ShowNotification("Standing down.");
        KillWindow();
        Menu::OpenAssignment();
    };

    auto* back = win->AddButton("~w~B  BACK", CRGBA(180, 190, 210));
    back->m_DrawTextAtCenter = true;
    back->onClick = [win]() {
        KillWindow();
        Menu::OpenMain();
    };

    Log::Info("Menu::OpenAssignment — ACTIVE ASSIGNMENT");
}

// ---------------------------------------------------------------------------
//  RADIO & DISPATCH
// ---------------------------------------------------------------------------
void Menu::OpenRadio()
{
    auto* mv = MV();
    if (!mv) return;

    KillWindow();

    IWindow* win = mv->AddWindow();
    g_ActiveWindow = win;
    m_State = MenuState::Radio;
    m_Visible = true;

    StyleWindow(win, "RADIO & DISPATCH", 100.0f);
    win->m_ShowBackButton = true;

    win->AddText("~y~DISPATCH CHANNEL", CRGBA(255, 200, 40));
    win->AddText("~w~Listen to updates and respond to alerts.", CRGBA(200, 210, 230));

    if (!Mod::m_IsAgent)
    {
        win->AddText("~r~Radio restricted to agents.", CRGBA(220, 120, 120));
    }
    else
    {
        win->AddText("~g~Channel open.", CRGBA(80, 200, 100));
        win->AddText("~s~[DISPATCH] All units maintain awareness.", CRGBA(160, 170, 190));
        win->AddText("~s~[DISPATCH] HQ secure at City Hall.", CRGBA(160, 170, 190));
        win->AddText("~s~Live radio net — coming soon.", CRGBA(140, 150, 170));

        auto* ack = win->AddButton("~w~ACKNOWLEDGE", CRGBA(200, 210, 230));
        ack->m_DrawTextAtCenter = true;
        ack->onClick = [win]() {
            Menu::ShowNotification("Copy that, Dispatch.");
            CleoFunctions::SHOW_TEXT_BOX("SS_ON");
        };
    }

    auto* back = win->AddButton("~w~B  BACK", CRGBA(180, 190, 210));
    back->m_DrawTextAtCenter = true;
    back->onClick = [win]() {
        KillWindow();
        Menu::OpenMain();
    };

    Log::Info("Menu::OpenRadio — RADIO & DISPATCH");
}

// ---------------------------------------------------------------------------
//  DEPARTMENT SERVICES
// ---------------------------------------------------------------------------
void Menu::OpenDeptServices()
{
    auto* mv = MV();
    if (!mv) return;

    KillWindow();

    IWindow* win = mv->AddWindow();
    g_ActiveWindow = win;
    m_State = MenuState::DeptServices;
    m_Visible = true;

    StyleWindow(win, "DEPARTMENT SERVICES", 90.0f);
    win->m_ShowBackButton = true;

    win->AddText("~y~SERVICES & SUPPORT", CRGBA(255, 200, 40));

    auto addSvc = [&](const char* title, const char* desc) {
        auto* b = win->AddButton(title, CRGBA(200, 210, 230));
        b->onClick = [desc]() {
            Menu::ShowNotification(desc);
        };
        win->AddText(std::string("~s~  ") + desc, CRGBA(140, 150, 170));
    };

    addSvc("~w~Security Briefings", "Get latest security updates.");
    addSvc("~w~Training Programs", "Improve your skills.");
    addSvc("~w~Equipment Access", "Obtain authorized gear.");
    addSvc("~w~Special Transport", "Request official transport.");
    addSvc("~w~Emergency Support", "Get immediate assistance.");

    win->AddText("~s~Full systems unlock in future updates.", CRGBA(120, 130, 150));

    auto* back = win->AddButton("~w~B  BACK", CRGBA(180, 190, 210));
    back->m_DrawTextAtCenter = true;
    back->onClick = [win]() {
        KillWindow();
        Menu::OpenMain();
    };

    Log::Info("Menu::OpenDeptServices — DEPARTMENT SERVICES");
}

// ---------------------------------------------------------------------------
//  AGENT COMMANDS
// ---------------------------------------------------------------------------
void Menu::OpenAgentCommands()
{
    auto* mv = MV();
    if (!mv) return;

    KillWindow();

    IWindow* win = mv->AddWindow();
    g_ActiveWindow = win;
    m_State = MenuState::AgentCommands;
    m_Visible = true;

    StyleWindow(win, "AGENT COMMANDS", 110.0f);
    win->m_ShowBackButton = true;

    win->AddText("~y~MANAGE AGENT OPTIONS", CRGBA(255, 200, 40));

    if (!Mod::m_IsAgent)
    {
        win->AddText("~r~Not an agent yet.", CRGBA(220, 120, 120));
        win->AddText("~w~Use Recruitment to apply.", CRGBA(200, 210, 230));
    }
    else
    {
        std::string dutyLabel = Mod::m_Enabled
            ? "~r~GO OFF DUTY"
            : "~g~GO ON DUTY";
        auto* duty = win->AddButton(dutyLabel, CRGBA(255, 215, 0));
        duty->m_DrawTextAtCenter = true;
        duty->onClick = [win]() {
            Mod::ToggleDuty(!Mod::m_Enabled);
            KillWindow();
            Menu::OpenAgentCommands();
        };

        win->AddText(Mod::m_Enabled
            ? "~g~You are ON DUTY."
            : "~w~You are OFF DUTY.", CRGBA(210, 215, 230));

        auto* profile = win->AddButton("~w~OPEN PROFILE", CRGBA(200, 210, 230));
        profile->m_DrawTextAtCenter = true;
        profile->onClick = [win]() {
            KillWindow();
            Menu::OpenProfile();
        };

        auto* credits = win->AddButton("~w~ABOUT / CREDITS", CRGBA(160, 170, 190));
        credits->m_DrawTextAtCenter = true;
        credits->onClick = [win]() {
            Mod::ShowCredits();
        };
    }

    auto* back = win->AddButton("~w~B  BACK", CRGBA(180, 190, 210));
    back->m_DrawTextAtCenter = true;
    back->onClick = [win]() {
        KillWindow();
        Menu::OpenMain();
    };

    Log::Info("Menu::OpenAgentCommands — AGENT COMMANDS");
}
