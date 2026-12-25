#include "Menu.h"
#include "CustomUI.h"
#include "../Utils/Log.h"
#include "../Utils/Branding.h"

#include "menuvsl/IMenuVSL.h"

MenuState Menu::m_State = MenuState::Closed;
bool Menu::m_Visible = false;
std::string Menu::m_NotificationText;
int Menu::m_NotificationTimer = 0;

void Menu::Init()
{
    Log::Info("Menu::Init() — CustomUI mockup driver");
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

    if (m_Visible)
        CustomUI::Update(dt);
}

void Menu::Draw()
{
    // Drawing is done in MenuVSL AddOnRender → CustomUI::Draw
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
    OpenScreen(MenuState::Recruitment);
    Log::Info("Menu::OpenRecruitment — CustomUI");
}

void Menu::OpenProfile()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::Profile);
    Log::Info("Menu::OpenProfile — CustomUI");
}

void Menu::OpenAssignment()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::Assignment);
    Log::Info("Menu::OpenAssignment — CustomUI");
}

void Menu::OpenRadio()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::Radio);
    Log::Info("Menu::OpenRadio — CustomUI");
}

void Menu::OpenDeptServices()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::DeptServices);
    Log::Info("Menu::OpenDeptServices — CustomUI");
}

void Menu::OpenAgentCommands()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::AgentCommands);
    Log::Info("Menu::OpenAgentCommands — CustomUI");
}
