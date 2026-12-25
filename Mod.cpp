#include "Mod.h"

#include "Utils/Log.h"
#include "Utils/Input.h"
#include "Utils/Config.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Branding.h"
#include "AgentProfile.h"
#include "SecretServiceHQ.h"
#include "Menu/Menu.h"
#include "Menu/Draw.h"
#include "Menu/CustomUI.h"

unsigned int Mod::m_TimePassed = 0;
bool Mod::m_Enabled = false;
bool Mod::m_IsAgent = false;
bool Mod::m_DevMode = false;
bool Mod::m_HasCleoInitialized = false;

static const int MODEL_FBI_RANCHER = 490;
static const float FBI_NEAR_DIST = 6.0f;

void Mod::Init()
{
    Log::Info("Mod::Init()");

    AgentProfile::Load();
    SecretServiceHQ::Init();
    Menu::Init();

    if (AgentProfile::HasProfile())
    {
        m_IsAgent = true;
        Branding::UnlockFloatingLogo();
        Log::Info("Existing agent profile loaded. Rank: " + AgentProfile::GetRankName());
    }

    Log::Info("Mod::Init() complete (CLEO deferred until player is defined)");
}

void Mod::CleoInit()
{
    Log::Info("Mod::CleoInit() - player defined, CLEO is safe");

    SecretServiceHQ::CreateMarker();

    CleoFunctions::SHOW_TEXT_BOX("SS_RDY");
    Log::Info("SECRET SERVICE ready - MenuVSL native input test window will open.");

    // Test window opens automatically so the user does not need the broken
    // custom floating-logo touch path to reach the input test.
    Menu::OpenMain();

    Log::Info("Mod::CleoInit() complete");
}

static bool IsNearFBIRancher()
{
    if (!CleoFunctions::PLAYER_DEFINED(0))
        return false;

    CVector playerPos = CleoFunctions::GET_PLAYER_POSITION();
    if (playerPos.x == 0.0f && playerPos.y == 0.0f)
        return false;

    (void)MODEL_FBI_RANCHER;
    (void)FBI_NEAR_DIST;
    return false;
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

    // The test menu does not read Secret-Service touch state. MenuVSL's own
    // input/update loop processes IWindow button events before AddOnUpdate.
    Branding::Update(dt);
    SecretServiceHQ::Update(dt);
    Menu::Update(dt);

    if (!m_HasCleoInitialized) return;

    if (SecretServiceHQ::IsWaitingForRecruitChoice())
        return;

    if (Menu::m_Visible)
        return;

    bool nearFBI = IsNearFBIRancher();
    Branding::SetNearFBI(nearFBI);

    bool openMenu = false;

    if (Branding::WasLogoTapped())
        openMenu = true;

    if (Branding::IsFloatingUnlocked() && Menu::m_State == MenuState::Closed &&
        CleoFunctions::IS_WIDGET_PRESSED(37))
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
        if (m_IsAgent)
            Menu::OpenMain();
        else
            Menu::OpenRecruitment();
    }
}

void Mod::Draw()
{
    if (!m_HasCleoInitialized) return;

    SecretServiceHQ::Draw();
    Menu::Draw();

    // The diagnostic window is rendered by MenuVSL itself. Do not draw the
    // old custom hitbox UI in this input-isolation build.
    Branding::DrawHQWorldLogo();
    Branding::DrawFloatingLogo();
    Branding::DrawProximityTick();
}

void Mod::ToggleDuty(bool onDuty)
{
    m_Enabled = onDuty;
    Log::Info(onDuty ? "Agent is now ON DUTY" : "Agent is now OFF DUTY");
    Menu::ShowNotification(onDuty ? "ON DUTY" : "OFF DUTY");
    CleoFunctions::SHOW_TEXT_BOX(onDuty ? "SS_ON" : "SS_OFF");
}

void Mod::JoinAgency()
{
    if (m_IsAgent) return;

    AgentProfile::CreateNewProfile();
    m_IsAgent = true;
    Branding::UnlockFloatingLogo();

    Log::Info("Player has joined the Secret Service as Junior Agent");
    Menu::ShowNotification("Welcome to the Secret Service, Agent.");
    CleoFunctions::SHOW_TEXT_BOX("SS_YES");
}

void Mod::ShowCredits()
{
    Menu::ShowNotification("SECRET SERVICE by ZYL PRODUCTIONS");
    CleoFunctions::SHOW_TEXT_BOX("SS_RDY");
}
