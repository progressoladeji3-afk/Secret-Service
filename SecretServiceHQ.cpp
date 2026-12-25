#include "SecretServiceHQ.h"
#include "Mod.h"
#include "AgentProfile.h"
#include "Menu/Menu.h"
#include "Utils/Log.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Input.h"

bool SecretServiceHQ::m_Initialized = false;
Vec3 SecretServiceHQ::m_HQPosition = { 1481.0f, -1771.0f, 18.8f };
int SecretServiceHQ::m_MarkerHandle = 0;
int SecretServiceHQ::m_SphereHandle = 0;
bool SecretServiceHQ::m_PlayerNearHQ = false;
bool SecretServiceHQ::m_RecruitmentOpen = false;
RecruitState SecretServiceHQ::m_RecruitState = RecruitState::None;

static int s_NearTimer = 0;
static int s_MarkerRetryTimer = 0;
static int s_MarkerAttempts = 0;
static int s_PromptRepeatTimer = 0;
static int s_WidgetCooldown = 0;

void SecretServiceHQ::Init()
{
    Log::Info("SecretServiceHQ::Init()");
    m_Initialized = true;
    m_MarkerHandle = 0;
    m_SphereHandle = 0;
    m_RecruitState = RecruitState::None;
    m_RecruitmentOpen = false;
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

    m_PlayerNearHQ = IsPlayerNearHQ();

    // ----- Already an agent: optional short reminder once per visit -----
    if (Mod::m_IsAgent)
    {
        if (!m_PlayerNearHQ)
        {
            m_RecruitmentOpen = false;
            s_NearTimer = 0;
        }
        return;
    }

    // ----- Not an agent: recruitment flow -----
    if (m_PlayerNearHQ)
    {
        s_NearTimer += dt;

        // First time standing in marker long enough -> show welcome + choices
        if (m_RecruitState == RecruitState::None && s_NearTimer > 1000)
        {
            OpenRecruitmentPrompt();
        }

        // Waiting for Accept / Decline
        if (m_RecruitState == RecruitState::WaitingChoice)
        {
            // Re-show hint every ~4s so the player sees it
            s_PromptRepeatTimer += dt;
            if (s_PromptRepeatTimer > 4000)
            {
                s_PromptRepeatTimer = 0;
                CleoFunctions::SHOW_TEXT_BOX("SS_ACC"); // Accept / Decline hint (FXT)
                Log::Info("Recruitment: still waiting — phone widget = ACCEPT, walk away = DECLINE");
            }

            // ACCEPT: phone widget (37) — same control Danilo users already know
            s_WidgetCooldown += dt;
            if (s_WidgetCooldown > 350 && CleoFunctions::IS_WIDGET_PRESSED(37))
            {
                s_WidgetCooldown = 0;
                AcceptRecruitment();
            }

            // ACCEPT: top-left tap (if touch works on some devices)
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
        // Left the marker
        s_NearTimer = 0;
        s_PromptRepeatTimer = 0;

        if (m_RecruitState == RecruitState::WaitingChoice)
        {
            DeclineRecruitment();
        }
        else if (m_RecruitState == RecruitState::Declined || m_RecruitState == RecruitState::Accepted)
        {
            // Allow a new visit later only if they declined (accepted = now agent)
            if (m_RecruitState == RecruitState::Declined)
                m_RecruitState = RecruitState::None;
        }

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

    // Welcome + instructions (FXT keys; fallback HELP16 if FXT missing)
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
