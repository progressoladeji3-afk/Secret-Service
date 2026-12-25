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
int SecretServiceHQ::m_LogoObject = 0;
int SecretServiceHQ::m_LogoModelId = 1226; // default: bollard-style pedestal (vanilla SA)
bool SecretServiceHQ::m_PlayerNearHQ = false;
bool SecretServiceHQ::m_RecruitmentOpen = false;
RecruitState SecretServiceHQ::m_RecruitState = RecruitState::None;

static int s_NearTimer = 0;
static int s_MarkerRetryTimer = 0;
static int s_MarkerAttempts = 0;
static int s_PromptRepeatTimer = 0;
static int s_WidgetCooldown = 0;
static int s_LogoLoadTimer = 0;
static int s_LogoAttempts = 0;
static bool s_LogoRequested = false;

void SecretServiceHQ::Init()
{
    Log::Info("SecretServiceHQ::Init()");
    m_Initialized = true;
    m_MarkerHandle = 0;
    m_SphereHandle = 0;
    m_LogoObject = 0;
    m_RecruitState = RecruitState::None;
    m_RecruitmentOpen = false;
    s_LogoRequested = false;
    s_LogoAttempts = 0;

    // Optional override from settings (LogoModelId=xxxx in future ini)
    // For now default 1226; user can change via code/config later.
    m_LogoModelId = SSConfig::GetLogoModelId();
    Log::Info("HQ logo model ID: " + std::to_string(m_LogoModelId));
}

bool SecretServiceHQ::IsWaitingForRecruitChoice()
{
    return m_RecruitState == RecruitState::WaitingChoice;
}

void SecretServiceHQ::Update(int dt)
{
    if (!m_Initialized) return;
    if (!Mod::m_HasCleoInitialized) return;

    // Retry marker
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

    // 3D logo object — request model, wait until loaded, then create
    if (m_LogoObject == 0 && s_LogoAttempts < 8)
    {
        if (!s_LogoRequested)
        {
            CleoFunctions::REQUEST_MODEL(m_LogoModelId);
            s_LogoRequested = true;
            s_LogoLoadTimer = 0;
            Log::Info("REQUEST_MODEL logo " + std::to_string(m_LogoModelId));
        }

        s_LogoLoadTimer += dt;
        if (s_LogoLoadTimer > 400)
        {
            s_LogoLoadTimer = 0;
            if (CleoFunctions::HAS_MODEL_LOADED(m_LogoModelId))
            {
                CreateLogoObject();
            }
            else
            {
                s_LogoAttempts++;
                CleoFunctions::REQUEST_MODEL(m_LogoModelId);
                Log::Info("Waiting for logo model load... attempt " + std::to_string(s_LogoAttempts));
            }
        }
    }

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

void SecretServiceHQ::CreateLogoObject()
{
    if (m_LogoObject != 0) return;

    // Slightly above ground so it sits on the plaza, not buried
    float x = m_HQPosition.x;
    float y = m_HQPosition.y;
    float z = m_HQPosition.z - 0.95f; // bollard sits on ground under marker height

    int h = CleoFunctions::CREATE_OBJECT(m_LogoModelId, x, y, z);
    Log::Info("HQ logo object handle (raw): " + std::to_string(h) +
              " model=" + std::to_string(m_LogoModelId));

    if (h != 0)
    {
        m_LogoObject = h;
        CleoFunctions::SET_OBJECT_HEADING(m_LogoObject, 0.0f);
        CleoFunctions::FREEZE_OBJECT_POSITION(m_LogoObject, true);
        CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(m_LogoModelId);
        Log::Info("3D HQ logo object created and frozen in place");
    }
    else
    {
        Log::Error("CREATE_OBJECT failed for logo model " + std::to_string(m_LogoModelId));
        s_LogoAttempts++;
        s_LogoRequested = false; // allow retry
    }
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

void SecretServiceHQ::RemoveLogoObject()
{
    if (m_LogoObject != 0)
    {
        CleoFunctions::DELETE_OBJECT(m_LogoObject);
        m_LogoObject = 0;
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
