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

unsigned int Mod::m_TimePassed = 0;
bool Mod::m_Enabled = false;
bool Mod::m_IsAgent = false;
bool Mod::m_DevMode = false;
bool Mod::m_HasCleoInitialized = false;

// FBI Rancher model ID (GTA SA)

void Mod::Init()
{
    Log::Info("Mod::Init()");

    AgentProfile::Load();
    SecretServiceHQ::Init();
    Menu::Init();

    if (AgentProfile::HasProfile())
    {
        m_IsAgent = true;
        // Existing agents already know the HQ — unlock floating logo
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

// Simple scan placeholder — full vehicle-pool iteration can be added later
// Police, emergency, federal and military vehicles
static bool IsGovernmentVehicle(int model)
{
    switch (model)
    {
    case 407: case 544:                     // fire trucks
    case 416:                               // ambulance
    case 425: case 497: case 520:           // Hunter, police Maverick, Hydra
    case 427: case 601:                     // Enforcer, SWAT tank
    case 430:                               // police boat
    case 432: case 433: case 470:           // Rhino, Barracks, Patriot
    case 490: case 528:                     // FBI Rancher, FBI Truck
    case 523:                               // police bike
    case 596: case 597: case 598: case 599: // police cars and ranger
        return true;
    default:
        return false;
    }
}

// True when the player is beside (or in) one of those vehicles.
static bool IsNearGovernmentVehicle()
{
    IMenuVSL* mv = reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
    if (!mv || !CleoFunctions::PLAYER_DEFINED(0))
        return false;

    CVector player = CleoFunctions::GET_PLAYER_POSITION();
    if (player.x == 0.0f && player.y == 0.0f)
        return false;

    for (const MVehicle& vehicle : mv->GetVehicles())
    {
        if (!IsGovernmentVehicle(CleoFunctions::GET_CAR_MODEL(vehicle.hVehicle)))
            continue;
        CVector car = CleoFunctions::GET_CAR_POSITION(vehicle.hVehicle);
        if (CleoFunctions::DISTANCE_BETWEEN_POINTS(player.x, player.y, player.z,
                                                   car.x, car.y, car.z) < 5.0f)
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

    // While recruitment window is open, don't open main menu
    if (SecretServiceHQ::IsWaitingForRecruitChoice())
        return;

    if (Menu::m_Visible)
        return;

    // Update proximity tick for FBI Rancher / HQ
    // Show the tick button beside police and government vehicles
    static int s_VehicleCheck = 0;
    s_VehicleCheck += dt;
    if (s_VehicleCheck >= 400)
    {
        s_VehicleCheck = 0;
        Branding::SetNearFBI(IsNearGovernmentVehicle());
    }

    bool openMenu = false;

    // Primary: tap the floating Secret Service logo (only after unlocked)
    if (Branding::WasLogoTapped())
        openMenu = true;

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
    // MenuVSL draws windows + floating logo via AddOnRender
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

    AgentProfile::CreateNewProfile();
    m_IsAgent = true;
    Branding::UnlockFloatingLogo();

    Log::Info("Player has joined the Secret Service as Junior Agent");
    Menu::ShowNotification("Welcome to the Secret Service, Agent.");
    CleoFunctions::SHOW_TEXT_BOX("SS_YES");
}

void Mod::ShowCredits()
{
    Menu::ShowNotification("SECRET SERVICE v0.2.2 by Progress");
    CleoFunctions::SHOW_TEXT_BOX("SS_RDY");
}
