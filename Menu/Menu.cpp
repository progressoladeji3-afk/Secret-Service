#include "Menu.h"
#include "Draw.h"
#include "../Mod.h"
#include "../AgentProfile.h"
#include "../Utils/Log.h"
#include "../Utils/Input.h"
#include "../Utils/CleoFunctions.h"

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
    Log::Info("Menu::Init() - native drawn menu ready");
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
    // Toast / help strip
    if (!m_NotificationText.empty())
    {
        Draw::DrawRect(40.0f, 40.0f, 420.0f, 52.0f, 0, 0, 0, 210);
        Draw::DrawText(m_NotificationText, 52.0f, 54.0f, 255, 255, 255);
    }

    if (!m_Visible || m_State == MenuState::Closed)
        return;

    float panelHeight = 70.0f + (m_Items.size() * (m_ItemHeight + 6.0f));

    // Panel background
    Draw::DrawRect(m_MenuX - 12.0f, m_MenuY - 48.0f, m_ItemWidth + 24.0f, panelHeight, 10, 14, 24, 235);

    // Gold accent bar under title
    Draw::DrawRect(m_MenuX - 12.0f, m_MenuY - 48.0f, m_ItemWidth + 24.0f, 4.0f, 255, 200, 40, 255);

    std::string title = "SECRET SERVICE";
    if (m_State == MenuState::Recruitment) title = "RECRUITMENT";
    else if (m_State == MenuState::Career) title = "CAREER PROFILE";

    Draw::DrawText(title, m_MenuX, m_MenuY - 36.0f, 255, 215, 0);

    for (size_t i = 0; i < m_Items.size(); i++)
    {
        float y = m_MenuY + (i * (m_ItemHeight + 6.0f));
        if (m_Items[i].enabled)
            Draw::DrawRect(m_MenuX, y, m_ItemWidth, m_ItemHeight, 28, 42, 68, 255);
        else
            Draw::DrawRect(m_MenuX, y, m_ItemWidth, m_ItemHeight, 36, 36, 40, 170);

        int tr = m_Items[i].enabled ? 255 : 160;
        int tg = m_Items[i].enabled ? 255 : 160;
        int tb = m_Items[i].enabled ? 255 : 160;
        Draw::DrawText(m_Items[i].label, m_MenuX + 14.0f, y + 14.0f, tr, tg, tb);
    }
}

void Menu::OpenMain()
{
    BuildMainItems();
    m_State = MenuState::Main;
    m_Visible = true;
    Log::Info("Menu::OpenMain");
    m_NotificationText = "Secret Service menu";
    m_NotificationTimer = 2000;
    CleoFunctions::SHOW_TEXT_BOX("SS_MENU");
}

void Menu::OpenRecruitment()
{
    BuildRecruitmentItems();
    m_State = MenuState::Recruitment;
    m_Visible = true;
    Log::Info("Menu::OpenRecruitment");
    m_NotificationText = "Recruitment desk";
    m_NotificationTimer = 2500;
    CleoFunctions::SHOW_TEXT_BOX("SS_WEL");
}

void Menu::OpenCareer()
{
    BuildCareerItems();
    m_State = MenuState::Career;
    m_Visible = true;
    std::string msg = AgentProfile::GetRankName() + "  |  Rep " +
                      std::to_string(AgentProfile::m_Reputation);
    Log::Info("Menu::OpenCareer - " + msg);
    m_NotificationText = msg;
    m_NotificationTimer = 3000;
    CleoFunctions::SHOW_TEXT_BOX("SS_CARE");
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
        m_Items.push_back({ "> Join the Secret Service", []() { Mod::JoinAgency(); Menu::Close(); } });
    }
    else
    {
        std::string duty = Mod::m_Enabled ? "> Go OFF duty" : "> Go ON duty";
        m_Items.push_back({ duty, []() { Mod::ToggleDuty(!Mod::m_Enabled); Menu::OpenMain(); } });

        m_Items.push_back({ "> Career profile", []() { Menu::OpenCareer(); } });
        m_Items.push_back({ "  Assignments (soon)", nullptr, false });
        m_Items.push_back({ "  Radio (soon)", nullptr, false });
    }

    m_Items.push_back({ "X Close", []() { Menu::Close(); } });
}

void Menu::BuildRecruitmentItems()
{
    m_Items.clear();
    m_Items.push_back({ "> Accept - become Junior Agent", []() {
        Mod::JoinAgency();
        Menu::ShowNotification("Welcome to the Service, Agent.");
        Menu::Close();
    }});
    m_Items.push_back({ "X Decline", []() { Menu::Close(); } });
}

void Menu::BuildCareerItems()
{
    m_Items.clear();

    m_Items.push_back({ "Rank: " + AgentProfile::GetRankName(), nullptr, false });
    m_Items.push_back({ "Reputation: " + std::to_string(AgentProfile::m_Reputation), nullptr, false });
    m_Items.push_back({ "Protections: " + std::to_string(AgentProfile::m_SuccessfulProtections), nullptr, false });
    m_Items.push_back({ "< Back", []() { Menu::OpenMain(); } });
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
