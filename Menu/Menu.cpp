#include "Menu.h"
#include "Draw.h"
#include "../Mod.h"
#include "../AgentProfile.h"
#include "../Utils/Log.h"
#include "../Utils/Input.h"
#include "../Utils/CleoFunctions.h"
#include "../Utils/Branding.h"

MenuState Menu::m_State = MenuState::Closed;
std::vector<MenuItem> Menu::m_Items;
std::string Menu::m_NotificationText;
int Menu::m_NotificationTimer = 0;
bool Menu::m_Visible = false;

float Menu::m_MenuX = 50.0f;
float Menu::m_MenuY = 120.0f;
float Menu::m_ItemWidth = 280.0f;
float Menu::m_ItemHeight = 48.0f;

void Menu::Init()
{
    Log::Info("Menu::Init() - Built-in menu ready");
    m_State = MenuState::Closed;
    m_Visible = false;
}

void Menu::Update(int dt)
{
    if (m_NotificationTimer > 0)
    {
        m_NotificationTimer -= dt;
        if (m_NotificationTimer <= 0)
        {
            m_NotificationText.clear();
            if (m_State == MenuState::Notification)
                m_State = MenuState::Closed;
        }
    }

    if (m_Visible)
        HandleTouch();
}

void Menu::Draw()
{
    // When MenuVSL is present, Branding::DrawMenuPanel draws the full UI via AddOnRender.
    // Built-in Draw path is a no-op stub (kept for future native CSprite2d work).
    if (Branding::HasMenuVSL())
        return;

    // Fallback: no visual panel without MenuVSL — notifications still show via GXT.
    if (!m_NotificationText.empty())
    {
        Draw::DrawRect(40.0f, 40.0f, 400.0f, 50.0f, 0, 0, 0, 200);
        Draw::DrawText(m_NotificationText, 50.0f, 52.0f, 255, 255, 255);
    }

    if (!m_Visible || m_State == MenuState::Closed)
        return;

    float panelHeight = 60.0f + (m_Items.size() * (m_ItemHeight + 6.0f));
    Draw::DrawRect(m_MenuX - 10.0f, m_MenuY - 40.0f, m_ItemWidth + 20.0f, panelHeight, 15, 20, 30, 230);

    std::string title = "SECRET SERVICE";
    if (m_State == MenuState::Recruitment) title = "RECRUITMENT";
    else if (m_State == MenuState::Career) title = "CAREER PROFILE";

    Draw::DrawText(title, m_MenuX, m_MenuY - 28.0f, 255, 215, 0);

    for (size_t i = 0; i < m_Items.size(); i++)
    {
        float y = m_MenuY + (i * (m_ItemHeight + 6.0f));
        if (m_Items[i].enabled)
            Draw::DrawRect(m_MenuX, y, m_ItemWidth, m_ItemHeight, 30, 45, 70, 255);
        else
            Draw::DrawRect(m_MenuX, y, m_ItemWidth, m_ItemHeight, 40, 40, 40, 180);
        Draw::DrawText(m_Items[i].label, m_MenuX + 12.0f, y + 14.0f, 255, 255, 255);
    }
}

void Menu::OpenMain()
{
    BuildMainItems();
    m_State = MenuState::Main;
    m_Visible = true;
    Log::Info("Menu::OpenMain");
    m_NotificationText = "SS Menu open";
    m_NotificationTimer = 2500;
    CleoFunctions::SHOW_TEXT_BOX("HELP16");

    // Without drawn menu: cycle duty if already an agent (keeps usability)
    if (!Branding::HasMenuVSL() && Mod::m_IsAgent)
    {
        Mod::ToggleDuty(!Mod::m_Enabled);
        Log::Info("Menu shortcut: toggled duty (no MenuVSL — text-only mode)");
    }
}

void Menu::OpenRecruitment()
{
    BuildRecruitmentItems();
    m_State = MenuState::Recruitment;
    m_Visible = true;
    Log::Info("Menu::OpenRecruitment");
    m_NotificationText = "Recruitment";
    m_NotificationTimer = 2500;
    CleoFunctions::SHOW_TEXT_BOX("HELP16");
}

void Menu::OpenCareer()
{
    BuildCareerItems();
    m_State = MenuState::Career;
    m_Visible = true;
    std::string msg = "Rank: " + AgentProfile::GetRankName() +
                      " Rep: " + std::to_string(AgentProfile::m_Reputation);
    Log::Info("Menu::OpenCareer - " + msg);
    m_NotificationText = msg;
    m_NotificationTimer = 3000;
    CleoFunctions::SHOW_TEXT_BOX("HELP16");
}

void Menu::Close()
{
    m_State = MenuState::Closed;
    m_Visible = false;
    m_Items.clear();
}

void Menu::ShowNotification(const std::string& text, int durationMs)
{
    m_NotificationText = text;
    m_NotificationTimer = durationMs;
    Log::Info("Notify: " + text);
}

void Menu::BuildMainItems()
{
    m_Items.clear();

    if (!Mod::m_IsAgent)
    {
        m_Items.push_back({ "Join Secret Service", []() { Mod::JoinAgency(); Menu::Close(); } });
    }
    else
    {
        m_Items.push_back({ "Toggle Duty (" + std::string(Mod::m_Enabled ? "ON" : "OFF") + ")",
            []() { Mod::ToggleDuty(!Mod::m_Enabled); Menu::OpenMain(); } });

        m_Items.push_back({ "Career Profile", []() { Menu::OpenCareer(); } });
        m_Items.push_back({ "Assignments (Coming Soon)", nullptr, false });
        m_Items.push_back({ "Radio (Coming Soon)", nullptr, false });
    }

    m_Items.push_back({ "Close", []() { Menu::Close(); } });
}

void Menu::BuildRecruitmentItems()
{
    m_Items.clear();
    m_Items.push_back({ "Accept - Become Junior Agent", []() {
        Mod::JoinAgency();
        Menu::ShowNotification("Welcome to the Secret Service!");
        Menu::Close();
    }});
    m_Items.push_back({ "Decline", []() { Menu::Close(); } });
}

void Menu::BuildCareerItems()
{
    m_Items.clear();

    std::string rankLine = "Rank: " + AgentProfile::GetRankName();
    std::string repLine  = "Reputation: " + std::to_string(AgentProfile::m_Reputation);
    std::string succLine = "Successful Protections: " + std::to_string(AgentProfile::m_SuccessfulProtections);

    m_Items.push_back({ rankLine, nullptr, false });
    m_Items.push_back({ repLine, nullptr, false });
    m_Items.push_back({ succLine, nullptr, false });
    m_Items.push_back({ "Back", []() { Menu::OpenMain(); } });
}

void Menu::HandleTouch()
{
    if (!Input::WasTouchJustReleased()) return;

    float tx = Input::GetTouchX();
    float ty = Input::GetTouchY();

    for (size_t i = 0; i < m_Items.size(); i++)
    {
        float y = m_MenuY + (i * (m_ItemHeight + 6.0f));

        if (tx >= m_MenuX && tx <= m_MenuX + m_ItemWidth &&
            ty >= y && ty <= y + m_ItemHeight)
        {
            if (m_Items[i].enabled && m_Items[i].onClick)
                m_Items[i].onClick();
            break;
        }
    }
}
