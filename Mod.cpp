#include "Mod.h"
#include "Kit.h"
#include "Ops.h"
#include "Hq.h"
#include "Interior.h"
#include "Lift.h"
#include "Gym.h"
#include "Seats.h"
#include "Team.h"
#include "Utils/Audio.h"

#include "Utils/Log.h"
#include "Utils/Input.h"
#include "Utils/Config.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Branding.h"
#include "AgentProfile.h"
#include "SecretServiceHQ.h"
#include "Compound.h"
#include "Site.h"
#include "Sit.h"
#include "Menu/Menu.h"
#include "Menu/Draw.h"

extern bool* userPaused;
extern bool* codePaused;

unsigned int Mod::m_TimePassed = 0;
bool Mod::m_Enabled = false;
bool Mod::m_IsAgent = false;
bool Mod::m_DevMode = false;
bool Mod::m_HasCleoInitialized = false;

void Mod::Init()
{
    Log::Info("Mod::Init()");

    AgentProfile::Load();
    Compound::Init();
    SecretServiceHQ::Init();
    Hq::Init();
    Interior::Init();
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
    Log::Info("SECRET SERVICE ready — go to the headquarters in Las Venturas (or FBI Rancher).");

    Log::Info("Mod::CleoInit() complete");
}

static bool s_SuitPending = false;
static int s_PreviewKit = -1; // -1 = the player's own rank

void Mod::WearSuit()
{
    s_PreviewKit = -1;
    s_SuitPending = true;
}

void Mod::PreviewNextKit()
{
    static int last = 0;
    last = (last + 1) % 8;
    s_PreviewKit = last;
    s_SuitPending = true;
    Menu::ShowNotification(std::string("Preview: ") + Kit::Name(last) + " - " + Kit::Guns(last), 5000);
}

void Mod::Update(int dt)
{
    if (dt > 60) dt = 60;

    m_TimePassed += dt;

    // While the menu or floating logo is being touched, the game ignores those swipes
    Input::SetGameTouchBlocked(Menu::m_Visible || Branding::IsHoldingLogo() || Ops::IsTouching() || Team::IsTouching() || Gym::IsTouching() || Seats::IsTouching());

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

    // Police leave agents alone
    static int s_PoliceTimer = 0;
    if (m_IsAgent && (s_PoliceTimer += dt) > 500 && CleoFunctions::PLAYER_DEFINED(0))
    {
        s_PoliceTimer = 0;
        CleoFunctions::NO_POLICE(0);
    }

    Ops::Update(dt);
    Team::Update(dt);
    Compound::Update(dt);
    Site::Update(dt);
    if (m_HasCleoInitialized) Sit::Update(dt);
    Hq::Update(dt);
    Interior::Update(dt);
    Lift::Update(dt);
    Gym::Update(dt);
    Seats::Update(dt);
    Audio::Update((userPaused && *userPaused) || (codePaused && *codePaused));
    Kit::Update();

    // Rebuilding CJ's model is only done with the menu closed, on foot, after a short pause
    static int s_SuitWait = 0;
    if (!s_SuitPending || Menu::m_Visible || !CleoFunctions::PLAYER_DEFINED(0) ||
        CleoFunctions::IS_PLAYER_IN_ANY_CAR(0))
        s_SuitWait = 0;
    else if ((s_SuitWait += dt) > 1000)
    {
        s_SuitWait = 0;
        s_SuitPending = false;
        Kit::Wear(s_PreviewKit >= 0 ? s_PreviewKit : static_cast<int>(AgentProfile::m_Rank));
    }

    // While recruitment window is open, don't open main menu
    if (SecretServiceHQ::IsWaitingForRecruitChoice())
        return;

    if (Menu::m_Visible)
        return;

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
    WearSuit();

    Log::Info("Player has joined the Secret Service as Junior Agent");
    Menu::ShowNotification("Welcome to the Secret Service, Agent.");
    CleoFunctions::SHOW_TEXT_BOX("SS_YES");
}

void Mod::ShowCredits()
{
    Menu::ShowNotification("SECRET SERVICE v0.2.2 by Progress");
    CleoFunctions::SHOW_TEXT_BOX("SS_RDY");
}
