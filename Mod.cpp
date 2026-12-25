#include "Mod.h"

#include "Utils/Log.h"
#include "Utils/Input.h"
#include "Utils/Config.h"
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

    Log::Info("Mod::Init() complete");
}

void Mod::Update(int dt)
{
    if (dt > 60) dt = 60;

    m_TimePassed += dt;

    // Core systems (order matters)
    Input::Update(dt);
    SecretServiceHQ::Update(dt);
    Menu::Update(dt);

    // Simple test open: if menu is closed and player taps top-left corner area
    // this lets us open the menu without needing the HQ for testing
    if (Menu::m_State == MenuState::Closed && Input::WasTouchJustReleased())
    {
        float tx = Input::GetTouchX();
        float ty = Input::GetTouchY();

        // Top-left 80x80 region opens main menu (temporary test control)
        if (tx < 80.0f && ty < 80.0f)
        {
            Menu::OpenMain();
        }
    }

    // Future systems (add in this order):
    // Assignments::Update(dt);
    // Convoy::Update(dt);
    // SecurityTeam::Update(dt);
    // Radio::Update(dt);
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
