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

static IWindow* g_MenuVSLTestWindow = nullptr;

static IMenuVSL* GetMenuVSL()
{
    return reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
}

static void RemoveTestWindow()
{
    if (g_MenuVSLTestWindow)
    {
        g_MenuVSLTestWindow->SetToBeRemoved();
        g_MenuVSLTestWindow = nullptr;
    }
}

static void OpenScreen(MenuState state, const char* screenName)
{
    IMenuVSL* mv = GetMenuVSL();
    if (!mv)
    {
        Log::Error("MenuVSL input test: interface unavailable");
        return;
    }

    RemoveTestWindow();

    Menu::m_State = state;
    Menu::m_Visible = true;

    IWindow* window = mv->AddWindow();
    if (!window)
    {
        Menu::m_Visible = false;
        Log::Error("MenuVSL input test: AddWindow returned null");
        return;
    }

    g_MenuVSLTestWindow = window;
    window->m_Title = "SECRET SERVICE - INPUT TEST";
    window->m_Position = CVector2D(250.0f, 120.0f);
    window->m_Width = 560.0f;
    window->m_TitleBackgroundColor = CRGBA(8, 22, 60, 255);
    window->m_SubTitleBackgroundColor = CRGBA(10, 28, 70, 255);
    window->m_ItemBackgroundColor = CRGBA(8, 22, 60, 220);

    window->AddText(std::string("SCREEN: ") + screenName, CRGBA(255, 200, 40, 255));
    window->AddText("Tap the green button below. MenuVSL will handle the touch event.", CRGBA(255, 255, 255, 255));

    IItem* testButton = window->AddButton("PRESS HERE - TEST TOUCH", CRGBA(25, 130, 65, 255));
    testButton->m_Size.y = 64.0f;
    testButton->onClick = [mv, testButton]() {
        testButton->m_Text = "TOUCH RECEIVED - TEST PASSED";
        mv->ShowPopup("SECRET SERVICE", "MenuVSL button callback received the touch.", CVector2D(180, 90), 3500);
        Log::Info("MENUVSL_INPUT_TEST: BUTTON CALLBACK RECEIVED");
    };

    IItem* closeButton = window->AddButton("CLOSE TEST WINDOW", CRGBA(35, 65, 120, 255));
    closeButton->m_Size.y = 56.0f;
    closeButton->onClick = []() {
        Menu::Close();
    };

    Log::Info(std::string("MenuVSL native input test window opened: ") + screenName);
}

void Menu::Init()
{
    Log::Info("Menu::Init() - MenuVSL native-window input test");
    m_State = MenuState::Closed;
    m_Visible = false;
    g_MenuVSLTestWindow = nullptr;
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

    // Touch and button hit-testing are intentionally handled by MenuVSL's
    // own Update()/IWindow implementation in this isolated test build.
}

void Menu::Draw()
{
}

void Menu::CloseActiveWindow()
{
    RemoveTestWindow();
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

    IMenuVSL* mv = GetMenuVSL();
    if (mv)
        mv->ShowPopup("U.S. SECRET SERVICE", text, CVector2D(180, 90), durationMs);
}

void Menu::OpenMain()
{
    if (!Branding::HasMenuVSL())
    {
        Log::Error("OpenMain: MenuVSL required");
        return;
    }
    OpenScreen(MenuState::Main, "CAREER COMMAND");
}

void Menu::OpenRecruitment()
{
    if (!Branding::HasMenuVSL()) return;
    if (Mod::m_IsAgent)
    {
        OpenMain();
        return;
    }
    OpenScreen(MenuState::Recruitment, "RECRUITMENT CENTER");
}

void Menu::OpenProfile()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::Profile, "CAREER PROFILE");
}

void Menu::OpenAssignment()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::Assignment, "ACTIVE ASSIGNMENT");
}

void Menu::OpenRadio()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::Radio, "RADIO DISPATCH");
}

void Menu::OpenDeptServices()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::DeptServices, "DEPARTMENT SERVICES");
}

void Menu::OpenAgentCommands()
{
    if (!Branding::HasMenuVSL()) return;
    OpenScreen(MenuState::AgentCommands, "AGENT COMMANDS");
}
