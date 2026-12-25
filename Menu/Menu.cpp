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

// Shared window chrome — deep navy + gold (USSS feel)
static void StyleWindow(IWindow* win, const char* title, float y = 120.0f)
{
    win->m_Title = title;
    win->m_Width = 460.0f;
    win->m_Position = CVector2D(180, y);
    win->m_TitleBackgroundColor = CRGBA(12, 28, 72, 255);      // deep navy
    win->m_ItemBackgroundColor = CRGBA(8, 14, 32, 200);
    win->m_MaxItemsPerPage = 10;
}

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
}

void Menu::Draw()
{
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
        mv->ShowPopup("SECRET SERVICE", text, CVector2D(200, 100), durationMs);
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
    Menu::m_State = MenuState::Recruitment;
    Menu::m_Visible = true;

    StyleWindow(win, "SECRET SERVICE", 140.0f);
    win->m_ShowBackButton = false;

    // Short lines so MenuVSL does not clip / stack text
    win->AddText("~y~U.S. SECRET SERVICE", CRGBA(255, 215, 0));
    win->AddText("~w~Protect. Serve. Defend.", CRGBA(210, 220, 240));
    win->AddText("~w~Join as Junior Agent?", CRGBA(230, 230, 230));

    auto* accept = win->AddButton("~g~ACCEPT — JOIN", CRGBA(40, 180, 90));
    accept->m_DrawTextAtCenter = true;
    accept->onClick = [win]() {
        win->SetToBeRemoved();
        g_ActiveWindow = nullptr;
        Menu::m_Visible = false;
        Menu::m_State = MenuState::Closed;
        SecretServiceHQ::AcceptRecruitment();
    };

    auto* decline = win->AddButton("~r~DECLINE", CRGBA(190, 60, 60));
    decline->m_DrawTextAtCenter = true;
    decline->onClick = [win]() {
        win->SetToBeRemoved();
        g_ActiveWindow = nullptr;
        Menu::m_Visible = false;
        Menu::m_State = MenuState::Closed;
        SecretServiceHQ::DeclineRecruitment();
    };

    Log::Info("Menu::OpenRecruitment (MenuVSL window)");
    // Do NOT also SHOW_TEXT_BOX here — was causing double text / overlap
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
    Menu::m_State = MenuState::Main;
    Menu::m_Visible = true;

    StyleWindow(win, "SECRET SERVICE HQ", 110.0f);
    win->m_ShowBackButton = false;

    if (!Mod::m_IsAgent)
    {
        win->AddText("~w~Status: ~r~CIVILIAN", CRGBA(200, 200, 200));
        win->AddText("~w~Report to LS City Hall to enlist.", CRGBA(180, 190, 210));

        auto* join = win->AddButton("~g~JOIN THE SERVICE", CRGBA(40, 180, 90));
        join->m_DrawTextAtCenter = true;
        join->onClick = [win]() {
            Mod::JoinAgency();
            win->SetToBeRemoved();
            g_ActiveWindow = nullptr;
            Menu::m_Visible = false;
            Menu::m_State = MenuState::Closed;
            Menu::OpenMain();
        };
    }
    else
    {
        std::string rankLine = "~y~RANK  ~w~" + AgentProfile::GetRankName();
        win->AddText(rankLine, CRGBA(255, 255, 255));

        std::string dutyLine = Mod::m_Enabled
            ? "~g~STATUS  ON DUTY"
            : "~w~STATUS  OFF DUTY";
        win->AddText(dutyLine, CRGBA(230, 230, 230));

        std::string dutyLabel = Mod::m_Enabled
            ? "~r~GO OFF DUTY"
            : "~g~GO ON DUTY";
        auto* duty = win->AddButton(dutyLabel, CRGBA(255, 215, 0));
        duty->m_DrawTextAtCenter = true;
        duty->onClick = [win]() {
            Mod::ToggleDuty(!Mod::m_Enabled);
            win->SetToBeRemoved();
            g_ActiveWindow = nullptr;
            Menu::m_Visible = false;
            Menu::m_State = MenuState::Closed;
            Menu::OpenMain();
        };

        auto* career = win->AddButton("~w~CAREER PROFILE", CRGBA(200, 210, 230));
        career->m_DrawTextAtCenter = true;
        career->onClick = [win]() {
            win->SetToBeRemoved();
            g_ActiveWindow = nullptr;
            Menu::OpenCareer();
        };

        win->AddText("~s~Assignments — coming soon", CRGBA(120, 130, 150));
        win->AddText("~s~Radio — coming soon", CRGBA(120, 130, 150));
    }

    auto* closeBtn = win->AddButton("~w~CLOSE", CRGBA(150, 155, 170));
    closeBtn->m_DrawTextAtCenter = true;
    closeBtn->onClick = [win]() {
        win->SetToBeRemoved();
        g_ActiveWindow = nullptr;
        Menu::m_Visible = false;
        Menu::m_State = MenuState::Closed;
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
    Menu::m_State = MenuState::Career;
    Menu::m_Visible = true;

    StyleWindow(win, "CAREER FILE", 120.0f);
    win->m_ShowBackButton = true;

    win->AddText("~y~Rank", CRGBA(255, 215, 0));
    win->AddText("~w~" + AgentProfile::GetRankName(), CRGBA(255, 255, 255));
    win->AddText("~y~Reputation  ~w~" + std::to_string(AgentProfile::m_Reputation), CRGBA(220, 220, 230));
    win->AddText("~y~Protections  ~w~" + std::to_string(AgentProfile::m_SuccessfulProtections), CRGBA(220, 220, 230));

    auto* back = win->AddButton("~w~BACK", CRGBA(180, 190, 210));
    back->m_DrawTextAtCenter = true;
    back->onClick = [win]() {
        win->SetToBeRemoved();
        g_ActiveWindow = nullptr;
        Menu::OpenMain();
    };

    Log::Info("Menu::OpenCareer (MenuVSL window)");
}
