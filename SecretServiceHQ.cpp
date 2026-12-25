#include "SecretServiceHQ.h"
#include "Mod.h"
#include "AgentProfile.h"
#include "Menu/Menu.h"
#include "Utils/Log.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Input.h"
#include "Utils/Config.h"

bool SecretServiceHQ::m_Initialized = false;
Vec3 SecretServiceHQ::m_HQPosition = { 1481.0f, -1771.0f, 18.8f };
int SecretServiceHQ::m_MarkerHandle = 0;
int SecretServiceHQ::m_SphereHandle = 0;
int SecretServiceHQ::m_DutyPickup = 0;
// 1247 = bribegold — vanilla 3D STAR pickup (same size class as 1210 briefcase)
// Texture-only TXD replace = USSS logo on a star shape. Keeps float+spin.
int SecretServiceHQ::m_PickupModelId = 1247;
bool SecretServiceHQ::m_PlayerNearHQ = false;
bool SecretServiceHQ::m_RecruitmentOpen = false;
RecruitState SecretServiceHQ::m_RecruitState = RecruitState::None;

// Spawn slightly below sphere center so the floating pickup sits IN the marker middle
static const float PICKUP_Z_OFFSET = -0.95f;

static int s_NearTimer = 0;
static int s_MarkerRetryTimer = 0;
static int s_MarkerAttempts = 0;
static int s_PromptRepeatTimer = 0;
static int s_WidgetCooldown = 0;
static int s_PickupRequestTimer = 0;
static bool s_PickupModelRequested = false;

void SecretServiceHQ::Init()
{
    Log::Info("SecretServiceHQ::Init()");
    m_Initialized = true;
    m_MarkerHandle = 0;
    m_SphereHandle = 0;
    m_DutyPickup = 0;
    m_RecruitState = RecruitState::None;
    m_RecruitmentOpen = false;
    s_PickupModelRequested = false;

    // Prefer settings override if present, else star 1247
    int fromCfg = SSConfig::GetLogoModelId();
    // GetLogoModelId default was 1226 (bollard). Treat 1226 as "use star default".
    if (fromCfg > 0 && fromCfg != 1226)
        m_PickupModelId = fromCfg;
    else
        m_PickupModelId = 1247;

    Log::Info("HQ pickup model ID: " + std::to_string(m_PickupModelId) +
              " (1247=star bribegold; replace TXD for USSS logo) Z offset=" +
              std::to_string(PICKUP_Z_OFFSET));
}

bool SecretServiceHQ::IsWaitingForRecruitChoice()
{
    return m_RecruitState == RecruitState::WaitingChoice;
}

void SecretServiceHQ::Update(int dt)
{
    if (!m_Initialized) return;
    if (!Mod::m_HasCleoInitialized) return;

    if (m_MarkerHandle == 0 && m_SphereHandle == 0 && s_MarkerAttempts < 5)
    {
        s_MarkerRetryTimer += dt;
        if (s_MarkerRetryTimer > 2500)
        {
            s_MarkerRetryTimer = 0;
            s_MarkerAttempts++;
            CreateMarker();
        }
    }

    UpdateDutyPickup(dt);

    m_PlayerNearHQ = IsPlayerNearHQ();

    if (Mod::m_IsAgent)
    {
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

        if (m_RecruitState == RecruitState::None && s_NearTimer > 1000)
            OpenRecruitmentPrompt();

        if (m_RecruitState == RecruitState::WaitingChoice)
        {
            s_PromptRepeatTimer += dt;
            if (s_PromptRepeatTimer > 4000)
            {
                s_PromptRepeatTimer = 0;
                CleoFunctions::SHOW_TEXT_BOX("SS_ACC");
                Log::Info("Recruitment: still waiting — phone widget = ACCEPT, walk away = DECLINE");
            }

            s_WidgetCooldown += dt;
            if (s_WidgetCooldown > 350 && CleoFunctions::IS_WIDGET_PRESSED(37))
            {
                s_WidgetCooldown = 0;
                AcceptRecruitment();
            }

            if (Input::WasTouchJustReleased())
            {
                float tx = Input::GetTouchX();
                float ty = Input::GetTouchY();
                if (tx < 150.0f && ty < 150.0f)
                    AcceptRecruitment();
            }
        }
    }
    else
    {
        s_NearTimer = 0;
        s_PromptRepeatTimer = 0;

        if (m_RecruitState == RecruitState::WaitingChoice)
            DeclineRecruitment();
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
    if (m_SphereHandle == 0)
    {
        int h = CleoFunctions::CREATE_SPHERE(
            m_HQPosition.x, m_HQPosition.y, m_HQPosition.z, 1.5f);
        Log::Info("HQ sphere handle (raw): " + std::to_string(h));
        if (h != 0)
            m_SphereHandle = h;
        else
            Log::Error("HQ sphere create returned 0");
    }

    if (m_MarkerHandle == 0)
    {
        int h = CleoFunctions::CREATE_MARKER_AT(
            m_HQPosition.x, m_HQPosition.y, m_HQPosition.z, 0, 3);
        Log::Info("HQ blip handle (raw): " + std::to_string(h));
        if (h != 0)
            m_MarkerHandle = h;
        else
            Log::Error("HQ blip create returned 0");
    }

    Log::Info("HQ at City Hall: " +
              std::to_string(m_HQPosition.x) + ", " +
              std::to_string(m_HQPosition.y) + ", " +
              std::to_string(m_HQPosition.z) +
              "  sphere=" + std::to_string(m_SphereHandle) +
              "  blip=" + std::to_string(m_MarkerHandle));
}

void SecretServiceHQ::UpdateDutyPickup(int dt)
{
    if (!CleoFunctions::PLAYER_DEFINED(0))
        return;

    CVector playerPos = CleoFunctions::GET_PLAYER_POSITION();
    float dist = CleoFunctions::DISTANCE_BETWEEN_POINTS(
        playerPos.x, playerPos.y, playerPos.z,
        m_HQPosition.x, m_HQPosition.y, m_HQPosition.z);

    if (dist < 100.0f)
    {
        if (m_SphereHandle == 0)
        {
            m_SphereHandle = CleoFunctions::CREATE_SPHERE(
                m_HQPosition.x, m_HQPosition.y, m_HQPosition.z, 1.5f);
            Log::Info("HQ sphere (pickup path): " + std::to_string(m_SphereHandle));
        }

        if (m_DutyPickup == 0)
        {
            if (!s_PickupModelRequested)
            {
                CleoFunctions::REQUEST_MODEL(m_PickupModelId);
                s_PickupModelRequested = true;
                s_PickupRequestTimer = 0;
                Log::Info("REQUEST_MODEL HQ pickup " + std::to_string(m_PickupModelId));
            }

            s_PickupRequestTimer += dt;
            if (s_PickupRequestTimer > 300)
            {
                s_PickupRequestTimer = 0;
                if (CleoFunctions::MODEL_AVAILABLE(m_PickupModelId))
                {
                    float px = m_HQPosition.x;
                    float py = m_HQPosition.y;
                    float pz = m_HQPosition.z + PICKUP_Z_OFFSET;

                    m_DutyPickup = CleoFunctions::CREATE_PICKUP(
                        m_PickupModelId, 6, px, py, pz);
                    Log::Info("HQ pickup created model=" + std::to_string(m_PickupModelId) +
                              " at (" + std::to_string(px) + ", " +
                              std::to_string(py) + ", " + std::to_string(pz) +
                              ") handle=" + std::to_string(m_DutyPickup));
                    if (m_DutyPickup != 0)
                        CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(m_PickupModelId);
                    else
                    {
                        s_PickupModelRequested = false;
                        CleoFunctions::REQUEST_MODEL(m_PickupModelId);
                    }
                }
                else
                {
                    CleoFunctions::REQUEST_MODEL(m_PickupModelId);
                }
            }
        }
    }
    else
    {
        if (m_DutyPickup != 0)
        {
            CleoFunctions::DESTROY_PICKUP(m_DutyPickup);
            m_DutyPickup = 0;
            s_PickupModelRequested = false;
            Log::Info("HQ pickup destroyed (player far)");
        }
    }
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

bool SecretServiceHQ::IsPlayerNearHQ()
{
    if (!CleoFunctions::PLAYER_DEFINED(0))
        return false;

    CVector playerPos = CleoFunctions::GET_PLAYER_POSITION();

    if (playerPos.x == 0.0f && playerPos.y == 0.0f && playerPos.z == 0.0f)
        return false;

    float dist = CleoFunctions::DISTANCE_BETWEEN_POINTS(
        playerPos.x, playerPos.y, playerPos.z,
        m_HQPosition.x, m_HQPosition.y, m_HQPosition.z
    );

    return dist < 8.0f;
}

void SecretServiceHQ::OpenRecruitmentPrompt()
{
    if (Mod::m_IsAgent) return;
    if (m_RecruitState == RecruitState::WaitingChoice) return;

    m_RecruitmentOpen = true;
    m_RecruitState = RecruitState::WaitingChoice;
    s_PromptRepeatTimer = 0;
    s_WidgetCooldown = 0;

    CleoFunctions::SHOW_TEXT_BOX("SS_WEL");
    Menu::ShowNotification("SECRET SERVICE — Accept: phone widget | Decline: walk away");

    Log::Info("Recruitment prompt opened — ACCEPT = phone widget (37) or top-left tap; DECLINE = leave marker");
}

void SecretServiceHQ::AcceptRecruitment()
{
    if (m_RecruitState != RecruitState::WaitingChoice) return;
    if (Mod::m_IsAgent) return;

    m_RecruitState = RecruitState::Accepted;
    m_RecruitmentOpen = false;

    Log::Info("Recruitment: ACCEPTED");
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
    CleoFunctions::SHOW_TEXT_BOX("SS_NO");
    Menu::ShowNotification("Recruitment declined.");
}
