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

// ---------------------------------------------------------------------------
// Init runs during OnModLoad. MUST NOT call any CLEO / ScriptCommand here.
// Same rule as Danilo1301 ModPolicia: wait for PLAYER_DEFINED in Update.
// ---------------------------------------------------------------------------
void Mod::Init()
{
    Log::Info("Mod::Init()");

    AgentProfile::Load();
    SecretServiceHQ::Init();   // flags only, no world objects
    Menu::Init();

    if (AgentProfile::HasProfile())
    {
        m_IsAgent = true;
        Log::Info("Existing agent profile loaded. Rank: " + AgentProfile::GetRankName());
    }

    // DO NOT call SHOW_TEXT_BOX or any ScriptCommand here — that crashed on load.
    Log::Info("Mod::Init() complete (CLEO deferred until player is defined)");
}

// ---------------------------------------------------------------------------
// Called exactly once, the first frame PLAYER_DEFINED(0) is true.
// Safe place for markers, spheres, text boxes, model loads, etc.
// ---------------------------------------------------------------------------
void Mod::CleoInit()
{
    Log::Info("Mod::CleoInit() — player defined, CLEO is safe");

    SecretServiceHQ::CreateMarker();

    // Log-only welcome (raw strings are not valid GXT keys; avoid SHOW_TEXT_BOX with free text)
    Log::Info("SECRET SERVICE ready — tap top-left for menu. HQ at LS City Hall.");

    Log::Info("Mod::CleoInit() complete");
}

void Mod::Update(int dt)
{
    if (dt > 60) dt = 60;

    m_TimePassed += dt;

    // Danilo pattern: wait until the player actor exists before any CLEO work
    if (!m_HasCleoInitialized && CleoFunctions::PLAYER_DEFINED(0))
    {
        m_HasCleoInitialized = true;
        CleoInit();
    }

    Input::Update(dt);
    SecretServiceHQ::Update(dt);
    Menu::Update(dt);

    // Top-left corner opens main menu (test control)
    // Only after CLEO is up so menu feedback is safe
    if (m_HasCleoInitialized &&
        Menu::m_State == MenuState::Closed &&
        Input::WasTouchJustReleased())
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
    // Match Danilo: skip draw work until CLEO side has started
    if (!m_HasCleoInitialized) return;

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
