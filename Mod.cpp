#include "Mod.h"

#include "Utils/Log.h"
#include "Utils/Input.h"
#include "Utils/Config.h"
#include "Utils/CleoFunctions.h"
#include "AgentProfile.h"
#include "SecretServiceHQ.h"
#include "Menu/Menu.h"
#include "Menu/Draw.h"

unsigned int Mod::m_TimePassed = 0;
bool Mod::m_Enabled = false;
bool Mod::m_IsAgent = false;
bool Mod::m_DevMode = false;

void Mod::Init()
{
    Log::Info("Mod::Init()");

    AgentProfile::Load();
    SecretServiceHQ::Init();
    Menu::Init();

    if (AgentProfile::HasProfile())
    {
        m_IsAgent = true;
        Log::Info("Existing agent profile loaded. Rank: " + AgentProfile::GetRankName());
    }

    // Visible proof the mod is alive (CLEO text box if SAUtils is present)
    CleoFunctions::SHOW_TEXT_BOX("SECRET SERVICE loaded - tap top-left for menu");

    Log::Info("Mod::Init() complete");
}

void Mod::Update(int dt)
{
    if (dt > 60) dt = 60;

    m_TimePassed += dt;

    Input::Update(dt);
    SecretServiceHQ::Update(dt);
    Menu::Update(dt);

    // Top-left corner opens main menu (test control)
    if (Menu::m_State == MenuState::Closed && Input::WasTouchJustReleased())
    {
        float tx = Input::GetTouchX();
        float ty = Input::GetTouchY();

        if (tx < 120.0f && ty < 120.0f)
        {
            Log::Info("Top-left tap -> OpenMain");
            Menu::OpenMain();
        }
    }
}

void Mod::Draw()
{
    SecretServiceHQ::Draw();
    Menu::Draw();
}

void Mod::ToggleDuty(bool onDuty)
{
    m_Enabled = onDuty;
    Log::Info(onDuty ? "Agent is now ON DUTY" : "Agent is now OFF DUTY");
    Menu::ShowNotification(onDuty ? "ON DUTY" : "OFF DUTY");
}

void Mod::JoinAgency()
{
    if (m_IsAgent) return;

    AgentProfile::CreateNewProfile();
    m_IsAgent = true;

    Log::Info("Player has joined the Secret Service as Junior Agent");
    Menu::ShowNotification("Welcome to the Secret Service, Agent.");
}

void Mod::ShowCredits()
{
    Menu::ShowNotification("SECRET SERVICE v0.1.0 by Progress");
}
