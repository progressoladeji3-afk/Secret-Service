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

    // If player already has a saved career, mark as agent
    if (AgentProfile::HasProfile())
    {
        m_IsAgent = true;
        Log::Info("Existing agent profile loaded. Rank: " + AgentProfile::GetRankName());
    }

    Log::Info("Mod::Init() complete");
}

void Mod::Update(int dt)
{
    if (dt > 60) dt = 60; // safety clamp

    m_TimePassed += dt;

    // Core systems
    SecretServiceHQ::Update(dt);
    Menu::Update(dt);
    Input::Update(dt);

    // Future systems will be added here in order:
    // Assignments::Update(dt);
    // Convoy::Update(dt);
    // SecurityTeam::Update(dt);
    // Radio::Update(dt);
}

void Mod::Draw()
{
    // World markers / 3D text for HQ
    SecretServiceHQ::Draw();

    // Built-in 2D menu
    Menu::Draw();
}

void Mod::ToggleDuty(bool onDuty)
{
    m_Enabled = onDuty;
    Log::Info(onDuty ? "Agent is now ON DUTY" : "Agent is now OFF DUTY");

    // Future: set player ignored by cops, wanted level, etc.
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
    // Simple text box for now
    Menu::ShowNotification("SECRET SERVICE v0.1.0 by Progress");
}
