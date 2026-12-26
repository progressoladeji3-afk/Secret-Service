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
#include "menuvsl/IMenuVSL.h"
#include <vector>

unsigned int Mod::m_TimePassed = 0;
bool Mod::m_Enabled = false;
bool Mod::m_IsAgent = false;
bool Mod::m_DevMode = false;
bool Mod::m_HasCleoInitialized = false;

static const int MODEL_FBI_RANCHER = 490;
static const float FBI_NEAR_DIST = 6.0f;
static int s_FbiScanTimer = 500;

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
    Log::Info("Mod::CleoInit() — player defined, CLEO is safe");

    SecretServiceHQ::CreateMarker();

    CleoFunctions::SHOW_TEXT_BOX("SS_RDY");
    Log::Info("SECRET SERVICE ready — go to LS City Hall red marker (or FBI Rancher).");

    Log::Info("Mod::CleoInit() complete");
}

static bool IsNearFBIRancher()
{
    if (!CleoFunctions::PLAYER_DEFINED(0))
        return false;

    CVector playerPos = CleoFunctions::GET_PLAYER_POSITION();
    if (playerPos.x == 0.0f && playerPos.y == 0.0f)
        return false;

    IMenuVSL* mv = reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
    if (!mv) return false;
    const std::vector<MVehicle> vehicles = mv->GetVehicles();
    for (const MVehicle& vehicle : vehicles) {
        if (vehicle.hVehicle <= 0) continue;
        if (CleoFunctions::GET_CAR_MODEL(vehicle.hVehicle) != MODEL_FBI_RANCHER) continue;
        float vx = 0.0f, vy = 0.0f, vz = 0.0f;
        CleoFunctions::GET_CAR_COORDINATES(vehicle.hVehicle, &vx, &vy, &vz);
        if (CleoFunctions::DISTANCE_BETWEEN_POINTS(playerPos.x, playerPos.y, playerPos.z, vx, vy, vz) <= FBI_NEAR_DIST)
            return true;
    }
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

    Input::Update(dt);
    Branding::Update(dt);
    SecretServiceHQ::Update(dt);
    Menu::Update(dt);

    if (!m_HasCleoInitialized) return;

    if (SecretServiceHQ::IsWaitingForRecruitChoice())
        return;

    if (Menu::m_Visible)
        return;

    s_FbiScanTimer += dt;
    if (s_FbiScanTimer >= 500) {
        s_FbiScanTimer = 0;
        Branding::SetNearFBI(IsNearFBIRancher());
    }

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

    const bool profileSaved = AgentProfile::CreateNewProfile();
    m_IsAgent = true;
    Branding::UnlockFloatingLogo();

    Log::Info("Player has joined the Secret Service as Junior Agent");
    if (profileSaved)
        Menu::ShowNotification("Welcome to the Secret Service, Agent.");
    else
        Menu::ShowNotification("WARNING: Profile could not be saved. It may not persist after restart.");
    CleoFunctions::SHOW_TEXT_BOX("SS_YES");
}

void Mod::ShowCredits()
{
    Menu::ShowNotification("SECRET SERVICE by ZYL PRODUCTIONS");
    CleoFunctions::SHOW_TEXT_BOX("SS_RDY");
}
