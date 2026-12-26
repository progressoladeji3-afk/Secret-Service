#include "Menu.h"
#include "CustomUI.h"
#include "../Utils/Log.h"
#include "../Utils/Branding.h"
#include "../Mod.h"

#include "menuvsl/IMenuVSL.h"

MenuState Menu::m_State = MenuState::Closed;
bool Menu::m_Visible = false;
std::string Menu::m_NotificationText;
int Menu::m_NotificationTimer = 0;

void Menu::Init()
{
    Log::Info("Menu::Init() — CustomUI driver");
    m_State = MenuState::Closed;
    m_Visible = false;
    CustomUI::Init();
}

void Menu::Update(int dt)
{
    if (m_NotificationTimer > 0)
    {
        m_NotificationTimer -= dt;
        if (m_NotificationTimer <= 0)
            m_NotificationText.clear();
    }

    extern bool* userPaused; extern bool* codePaused;
    bool paused = (userPaused && *userPaused) || (codePaused && *codePaused);
    if (m_Visible && !paused)
        CustomUI::Update(dt);
    else
        CustomUI::HideTouchButtons();
}

void Menu::Draw()
{
}

void Menu::CloseActiveWindow()
{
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

    IMenuVSL* mv = reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
    if (mv)
        mv->ShowPopup("U.S. SECRET SERVICE", text, CVector2D(180, 90), durationMs);
}

static void OpenScreen(MenuState s)
{
    Menu::m_State = s;
    Menu::m_Visible = true;
}

void Menu::OpenMain()
{
    if (!Branding::HasMenuVSL())
    {
        Log::Error("OpenMain: MenuVSL required for CustomUI");
        return;
    }
    OpenScreen(MenuState::Main);
    Log::Info("Menu::OpenMain — CAREER COMMAND (CustomUI)");
}

void Menu::OpenRecruitment()
{
    if (!Branding::HasMenuVSL()) return;
    // Already signed up — never open recruitment again
    if (Mod::m_IsAgent)
    {
        OpenMain();
        return;
    }
    OpenScreen(MenuState::Recruitment);
    Log::Info("Menu::OpenRecruitment — CustomUI");
}

void Menu::OpenProfile()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::Profile);
}

void Menu::OpenAssignment()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::Assignment);
}

void Menu::OpenRadio()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::Radio);
}

void Menu::OpenDeptServices()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::DeptServices);
}

void Menu::OpenAgentCommands()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::AgentCommands);
}
