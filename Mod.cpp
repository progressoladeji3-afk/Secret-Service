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
bool Mod::m_HasCleoInitialized = false;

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

    Log::Info("Mod::Init() complete (CLEO deferred until player is defined)");
}

void Mod::CleoInit()
{
    Log::Info("Mod::CleoInit() — player defined, CLEO is safe");

    SecretServiceHQ::CreateMarker();

    // Safe now: game world is up. HELP16 is a built-in GXT key (visible text box).
    CleoFunctions::SHOW_TEXT_BOX("HELP16");
    Log::Info("SECRET SERVICE ready — stand at LS City Hall red marker to join. Widget/menu for duty.");

    Log::Info("Mod::CleoInit() complete");
}

void Mod::Update(int dt)
{
    if (dt > 60) dt = 60;

    m_TimePassed += dt;

    if (!m_HasCleoInitialized && CleoFunctions::PLAYER_DEFINED(0))
    {
        m_HasCleoInitialized = true;
        CleoInit();
    }

    Input::Update(dt);
    SecretServiceHQ::Update(dt);
    Menu::Update(dt);

    if (!m_HasCleoInitialized) return;

    // --- Open main menu ---
    // 1) Top-left tap (needs touch symbol — may be unavailable)
    // 2) CLEO widget 37 (phone/widget) — Danilo-style fallback when native touch is missing
    bool openMenu = false;

    if (Menu::m_State == MenuState::Closed && Input::WasTouchJustReleased())
    {
        float tx = Input::GetTouchX();
        float ty = Input::GetTouchY();
        if (tx < 120.0f && ty < 120.0f)
            openMenu = true;
    }

    if (Menu::m_State == MenuState::Closed && CleoFunctions::IS_WIDGET_PRESSED(37))
    {
        static int s_WidgetCooldown = 0;
        s_WidgetCooldown += dt;
        if (s_WidgetCooldown > 400)
        {
            openMenu = true;
            s_WidgetCooldown = 0;
        }
    }

    if (openMenu)
    {
        Log::Info("OpenMain triggered");
        Menu::OpenMain();
    }
}

void Mod::Draw()
{
    if (!m_HasCleoInitialized) return;

    SecretServiceHQ::Draw();
    Menu::Draw();
}

void Mod::ToggleDuty(bool onDuty)
{
    m_Enabled = onDuty;
    Log::Info(onDuty ? "Agent is now ON DUTY" : "Agent is now OFF DUTY");
    Menu::ShowNotification(onDuty ? "ON DUTY" : "OFF DUTY");
    // Visible GXT feedback
    CleoFunctions::SHOW_TEXT_BOX("HELP16");
}

void Mod::JoinAgency()
{
    if (m_IsAgent) return;

    AgentProfile::CreateNewProfile();
    m_IsAgent = true;

    Log::Info("Player has joined the Secret Service as Junior Agent");
    Menu::ShowNotification("Welcome to the Secret Service, Agent.");
    CleoFunctions::SHOW_TEXT_BOX("HELP16");
}

void Mod::ShowCredits()
{
    Menu::ShowNotification("SECRET SERVICE v0.1.0 by Progress");
    CleoFunctions::SHOW_TEXT_BOX("HELP16");
}
