#include "Menu.h"
#include "../Mod.h"
#include "../AgentProfile.h"
#include "../Utils/Log.h"
#include "../Utils/Branding.h"
#include "../Utils/CleoFunctions.h"

#include "menuvsl/IMenuVSL.h"

MenuState Menu::m_State = MenuState::Closed;
bool Menu::m_Visible = false;
std::string Menu::m_NotificationText;
int Menu::m_NotificationTimer = 0;

static IWindow* g_ActiveWindow = nullptr;

void Menu::Init()
{
    Log::Info("Menu::Init() — MenuVSL window menus");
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

    // If window was closed by user (back / X), sync state
    if (g_ActiveWindow && m_Visible)
    {
        // GetIsActive returns false after SetToBeRemoved processed
        // Some builds keep pointer; we clear on button callbacks
    }
}

void Menu::Draw()
{
    // Windows are drawn by MenuVSL itself — nothing here
}

void Menu::CloseActiveWindow()
{
    if (g_ActiveWindow)
    {
        g_ActiveWindow->SetToBeRemoved();
        g_ActiveWindow = nullptr;
    }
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

    IMenuVSL* mv = reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
    if (mv)
        mv->ShowPopup("SECRET SERVICE", text, CVector2D(200, 120), durationMs);
}

void Menu::OpenRecruitment()
{
    IMenuVSL* mv = reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
    if (!mv)
    {
        Log::Error("OpenRecruitment: MenuVSL missing");
        CleoFunctions::SHOW_TEXT_BOX("SS_WEL");
        return;
    }

    CloseActiveWindow();

    IWindow* win = mv->AddWindow();
    g_ActiveWindow = win;
    m_State = MenuState::Recruitment;
    m_Visible = true;

    win->m_Title = "SECRET SERVICE";
    win->m_Width = 420.0f;
    win->m_Position = CVector2D(200, 160);
    win->m_TitleBackgroundColor = CRGBA(20, 40, 90, 255);
    win->m_ShowBackButton = false;

    win->AddText("~y~United States Secret Service", CRGBA(255, 215, 0));
    win->AddText("~w~Protect and serve. Join as Junior Agent?", CRGBA(220, 220, 220));
    win->AddText(" ", CRGBA(255, 255, 255));

    auto* accept = win->AddButton("~g~> Accept — become Junior Agent", CRGBA(80, 200, 80));
    accept->onClick = [win]() {
        Mod::JoinAgency();
        CleoFunctions::SHOW_TEXT_BOX("SS_YES");
        win->SetToBeRemoved();
        g_ActiveWindow = nullptr;
        m_Visible = false;
        m_State = MenuState::Closed;
    };

    auto* decline = win->AddButton("~r~X Decline", CRGBA(200, 80, 80));
    decline->onClick = [win]() {
        CleoFunctions::SHOW_TEXT_BOX("SS_NO");
        win->SetToBeRemoved();
        g_ActiveWindow = nullptr;
        m_Visible = false;
        m_State = MenuState::Closed;
    };

    Log::Info("Menu::OpenRecruitment (MenuVSL window)");
    CleoFunctions::SHOW_TEXT_BOX("SS_WEL");
}

void Menu::OpenMain()
{
    IMenuVSL* mv = reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
    if (!mv)
    {
        Log::Error("OpenMain: MenuVSL missing");
        CleoFunctions::SHOW_TEXT_BOX("SS_MENU");
        return;
    }

    CloseActiveWindow();

    IWindow* win = mv->AddWindow();
    g_ActiveWindow = win;
    m_State = MenuState::Main;
    m_Visible = true;

    win->m_Title = "SECRET SERVICE";
    win->m_Width = 420.0f;
    win->m_Position = CVector2D(200, 140);
    win->m_TitleBackgroundColor = CRGBA(20, 40, 90, 255);
    win->m_ShowBackButton = false;

    if (!Mod::m_IsAgent)
    {
        win->AddText("~w~You are not yet an agent.", CRGBA(200, 200, 200));
        auto* join = win->AddButton("~g~> Join the Secret Service", CRGBA(80, 200, 80));
        join->onClick = [win]() {
            Mod::JoinAgency();
            win->SetToBeRemoved();
            g_ActiveWindow = nullptr;
            m_Visible = false;
            m_State = MenuState::Closed;
            Menu::OpenMain();
        };
    }
    else
    {
        std::string rankLine = "~y~Rank: ~w~" + AgentProfile::GetRankName();
        win->AddText(rankLine, CRGBA(255, 255, 255));

        std::string dutyLabel = Mod::m_Enabled
            ? "~r~> Go OFF duty"
            : "~g~> Go ON duty";
        auto* duty = win->AddButton(dutyLabel, CRGBA(255, 255, 255));
        duty->onClick = [win]() {
            Mod::ToggleDuty(!Mod::m_Enabled);
            win->SetToBeRemoved();
            g_ActiveWindow = nullptr;
            m_Visible = false;
            m_State = MenuState::Closed;
            Menu::OpenMain();
        };

        auto* career = win->AddButton("~w~> Career profile", CRGBA(255, 255, 255));
        career->onClick = [win]() {
            win->SetToBeRemoved();
            g_ActiveWindow = nullptr;
            Menu::OpenCareer();
        };

        win->AddText("~s~  Assignments (soon)", CRGBA(140, 140, 140));
        win->AddText("~s~  Radio (soon)", CRGBA(140, 140, 140));
    }

    auto* closeBtn = win->AddButton("~w~X Close", CRGBA(180, 180, 180));
    closeBtn->onClick = [win]() {
        win->SetToBeRemoved();
        g_ActiveWindow = nullptr;
        m_Visible = false;
        m_State = MenuState::Closed;
    };

    Log::Info("Menu::OpenMain (MenuVSL window)");
}

void Menu::OpenCareer()
{
    IMenuVSL* mv = reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
    if (!mv) return;

    CloseActiveWindow();

    IWindow* win = mv->AddWindow();
    g_ActiveWindow = win;
    m_State = MenuState::Career;
    m_Visible = true;

    win->m_Title = "CAREER PROFILE";
    win->m_Width = 420.0f;
    win->m_Position = CVector2D(200, 140);
    win->m_TitleBackgroundColor = CRGBA(20, 40, 90, 255);
    win->m_ShowBackButton = true;

    win->AddText("~y~Rank: ~w~" + AgentProfile::GetRankName(), CRGBA(255, 255, 255));
    win->AddText("~w~Reputation: " + std::to_string(AgentProfile::m_Reputation), CRGBA(220, 220, 220));
    win->AddText("~w~Protections: " + std::to_string(AgentProfile::m_SuccessfulProtections), CRGBA(220, 220, 220));

    auto* back = win->AddButton("~w~< Back", CRGBA(200, 200, 200));
    back->onClick = [win]() {
        win->SetToBeRemoved();
        g_ActiveWindow = nullptr;
        Menu::OpenMain();
    };

    Log::Info("Menu::OpenCareer (MenuVSL window)");
    CleoFunctions::SHOW_TEXT_BOX("SS_CARE");
}
