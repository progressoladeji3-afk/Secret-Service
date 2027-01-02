#include "SecretServiceHQ.h"
#include "Compound.h"
#include "Seats.h"
#include "AgentProfile.h"
#include "Utils/Audio.h"
#include "Mod.h"
#include "AgentProfile.h"
#include "Menu/Menu.h"
#include "Utils/Log.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Input.h"
#include "Utils/Config.h"
#include "Utils/Branding.h"
#include "Team.h"
#include "Interior.h"
#include "HqTextures.h"

bool SecretServiceHQ::m_Initialized = false;
Vec3 SecretServiceHQ::m_HQPosition = { 0.0f, 0.0f, 0.0f };
int SecretServiceHQ::m_MarkerHandle = 0;
int SecretServiceHQ::m_SphereHandle = 0;
int SecretServiceHQ::m_DutyPickup = 0;
int SecretServiceHQ::m_PickupModelId = 1247;
bool SecretServiceHQ::m_PlayerNearHQ = false;
bool SecretServiceHQ::m_RecruitmentOpen = false;
RecruitState SecretServiceHQ::m_RecruitState = RecruitState::None;

static const float PICKUP_Z_OFFSET = -0.95f;
static const float HQ_NEAR_DIST = 1.2f;

static int s_NearTimer = 0;
static bool s_AgentInMarker = false;
static int s_AwayTimer = 0;
static int s_MarkerRetryTimer = 0;
static int s_MarkerAttempts = 0;
static int s_PromptRepeatTimer = 0;
static int s_PickupRequestTimer = 0;
static bool s_PickupModelRequested = false;

void SecretServiceHQ::Init()
{
    Log::Info("SecretServiceHQ::Init()");
    m_Initialized = true;
    Compound::Door(m_HQPosition.x, m_HQPosition.y, m_HQPosition.z);
    m_MarkerHandle = 0;
    m_SphereHandle = 0;
    m_DutyPickup = 0;
    m_RecruitState = RecruitState::None;
    m_RecruitmentOpen = false;
    s_PickupModelRequested = false;

    int fromCfg = SSConfig::GetLogoModelId();
    if (fromCfg > 0 && fromCfg != 1226)
        m_PickupModelId = fromCfg;
    else
        m_PickupModelId = 1247;

    Log::Info("HQ pickup model ID: " + std::to_string(m_PickupModelId) +
              " (1247=star) Z offset=" + std::to_string(PICKUP_Z_OFFSET) +
              " nearDist=" + std::to_string(HQ_NEAR_DIST));
}

bool SecretServiceHQ::IsWaitingForRecruitChoice()
{
    return m_RecruitState == RecruitState::WaitingChoice;
}

// The application: sent to Recruitment, answered after half a minute
static int s_Waited = 0, s_CalledFor = 0;
static bool s_Called = false, s_Reminded = false;
static const int REVIEW_MS = 30000;

void SecretServiceHQ::SubmitApplication()
{
    if (m_RecruitState != RecruitState::WaitingChoice || Mod::m_IsAgent) return;
    m_RecruitState = RecruitState::Reviewing;
    m_RecruitmentOpen = false;
    s_Waited = s_CalledFor = 0;
    s_Called = s_Reminded = false;
    Menu::Close();
    Team::DeskSay("applied", 9000);
    Menu::ShowNotification("Application sent to Recruitment and Applicant Screening. Take a seat.", 6000);
    Log::Info("Recruitment: application under review");
}

static void Review(int dt)
{
    const bool inside = Interior::Inside();
    if (!s_Called)
    {
        s_Waited += dt;
        if (s_Waited < REVIEW_MS || !inside || Audio::Busy()) return;
        s_Called = true;
        s_CalledFor = 0;
        s_Reminded = false;
        Team::DeskSay("results", 5000);
        return;
    }
    if (!inside) { s_Called = false; return; } // she calls again when he is back
    s_CalledFor += dt;

    if (SecretServiceHQ::m_PlayerNearHQ && !Seats::IsSitting())
    {
        if (Audio::Busy()) return;
        // the record decides: no wanted stars and no bad reputation
        const bool approved = CleoFunctions::GET_WANTED_LEVEL(0) == 0 && AgentProfile::m_Reputation >= 0;
        Team::DeskSay(approved ? "approved" : "declined", 11000);
        SecretServiceHQ::m_RecruitState = approved ? RecruitState::Accepted : RecruitState::Declined;
        Log::Info(approved ? "Recruitment: ACCEPTED" : "Recruitment: not approved");
        if (approved)
        {
            s_AgentInMarker = true; // no menu over her words
            Mod::JoinAgency();
        }
        return;
    }
    if (!s_Reminded && s_CalledFor > 12000 && !Audio::Busy())
    {
        s_Reminded = true;
        Team::DeskSay("comeover", 6000);
    }
}

void SecretServiceHQ::Update(int dt)
{
    if (!m_Initialized) return;
    if (!Mod::m_HasCleoInitialized) return;

    if (m_MarkerHandle == 0 && s_MarkerAttempts < 5)
    {
        s_MarkerRetryTimer += dt;
        if (s_MarkerRetryTimer > 2500)
        {
            s_MarkerRetryTimer = 0;
            s_MarkerAttempts++;
            CreateMarker();
        }
    }

    // the radar pictures are reloaded with a new game, so keep our badge in place
    static int icon = 0;
    if ((icon += dt) >= 1000)
    {
        icon = 0;
        HqTextures::RadarIcon();
    }

    m_PlayerNearHQ = IsPlayerNearHQ();

    if (m_PlayerNearHQ)
        Branding::UnlockFloatingLogo();

    if (m_RecruitState == RecruitState::Reviewing)
    {
        Review(dt);
        return;
    }

    if (Mod::m_IsAgent)
    {
        // Walking into the marker opens the main menu, once per visit.
        if (m_PlayerNearHQ)
        {
            s_AwayTimer = 0;
            if (!s_AgentInMarker)
            {
                s_AgentInMarker = true;
                Team::Welcome(true);
                if (!Menu::m_Visible)
                    Menu::OpenMain();
            }
        }
        else if (s_AgentInMarker)
        {
            s_AwayTimer += dt;
            if (s_AwayTimer > 1500)
                s_AgentInMarker = false;
        }

        if (!m_PlayerNearHQ)
        {
            m_RecruitmentOpen = false;
            s_NearTimer = 0;
        }
        return;
    }

    if (m_PlayerNearHQ)
    {
        s_NearTimer += dt;

        if (m_RecruitState == RecruitState::None && s_NearTimer > 800)
            OpenRecruitmentPrompt();

    }
    else
    {
        s_NearTimer = 0;
        s_PromptRepeatTimer = 0;

        if (m_RecruitState == RecruitState::WaitingChoice)
        {
            DeclineRecruitment();
        }
        else if (m_RecruitState == RecruitState::Declined)
            m_RecruitState = RecruitState::None;

        m_RecruitmentOpen = false;
    }
}

void SecretServiceHQ::Draw()
{
}

void SecretServiceHQ::CreateMarker()
{
    if (m_MarkerHandle != 0) return;

    // only our badge on the radar: the doors need no ring or pickup
    const int icon = HqTextures::RadarIcon();
    m_MarkerHandle = icon
        ? CleoFunctions::CREATE_SPRITE_BLIP(m_HQPosition.x, m_HQPosition.y, m_HQPosition.z, icon)
        : CleoFunctions::CREATE_MARKER_AT(m_HQPosition.x, m_HQPosition.y, m_HQPosition.z, 5, 3);
    Log::Info("HQ blip handle " + std::to_string(m_MarkerHandle) + ", icon " + std::to_string(icon));
}

void SecretServiceHQ::DestroyDutyPickup()
{
    if (m_DutyPickup != 0)
    {
        CleoFunctions::DESTROY_PICKUP(m_DutyPickup);
        m_DutyPickup = 0;
    }
    s_PickupModelRequested = false;
}

void SecretServiceHQ::RemoveMarker()
{
    if (m_SphereHandle != 0)
    {
        CleoFunctions::DESTROY_SPHERE(m_SphereHandle);
        m_SphereHandle = 0;
    }
    if (m_MarkerHandle != 0)
    {
        CleoFunctions::DISABLE_MARKER(m_MarkerHandle);
        m_MarkerHandle = 0;
    }
    DestroyDutyPickup();
}

void SecretServiceHQ::MoveMarker()
{
    RemoveMarker();
    Compound::Door(m_HQPosition.x, m_HQPosition.y, m_HQPosition.z);
    CreateMarker();
}

// "Near HQ" now means standing at the reception desk inside; the door only lets CJ in
bool SecretServiceHQ::IsPlayerNearHQ()
{
    if (!Interior::Inside())
        return false;

    CVector playerPos = CleoFunctions::GET_PLAYER_POSITION();
    float x, y, z;
    Interior::ReceptionPoint(x, y, z);
    return CleoFunctions::DISTANCE_BETWEEN_POINTS(playerPos.x, playerPos.y, playerPos.z, x, y, z) < 1.3f; // at her desk, not on the sofa
}

void SecretServiceHQ::OpenRecruitmentPrompt()
{
    if (Mod::m_IsAgent) return;
    if (m_RecruitState == RecruitState::WaitingChoice) return;

    m_RecruitmentOpen = true;
    m_RecruitState = RecruitState::WaitingChoice;
    s_PromptRepeatTimer = 0;

    Branding::UnlockFloatingLogo();

    if (Branding::HasMenuVSL())
        Menu::OpenRecruitment();
    else
    {
        CleoFunctions::SHOW_TEXT_BOX("SS_WEL");
        Menu::ShowNotification("SECRET SERVICE — Install MenuVSL to apply | Walk away to decline");
    }

    Team::Welcome(false);
    Log::Info("Recruitment prompt opened");
}

void SecretServiceHQ::AcceptRecruitment()
{
    if (m_RecruitState != RecruitState::WaitingChoice) return;
    if (Mod::m_IsAgent) return;

    m_RecruitState = RecruitState::Accepted;
    m_RecruitmentOpen = false;

    Log::Info("Recruitment: ACCEPTED");
    Menu::Close();
    CleoFunctions::SHOW_TEXT_BOX("SS_YES");
    Menu::ShowNotification("Welcome to the Secret Service, Agent.");
    Mod::JoinAgency();
}

void SecretServiceHQ::DeclineRecruitment()
{
    if (m_RecruitState != RecruitState::WaitingChoice) return;

    m_RecruitState = RecruitState::Declined;
    m_RecruitmentOpen = false;

    Log::Info("Recruitment: DECLINED (left marker)");
    Menu::Close();
    CleoFunctions::SHOW_TEXT_BOX("SS_NO");
}
