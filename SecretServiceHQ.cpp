#include "SecretServiceHQ.h"
#include "Mod.h"
#include "AgentProfile.h"
#include "Menu/Menu.h"
#include "Utils/Log.h"
#include "Utils/CleoFunctions.h"

bool SecretServiceHQ::m_Initialized = false;
// Los Santos City Hall (Commerce) — thematic Secret Service HQ
Vec3 SecretServiceHQ::m_HQPosition = { 1481.0f, -1771.0f, 18.8f };
int SecretServiceHQ::m_MarkerHandle = 0;
int SecretServiceHQ::m_SphereHandle = 0;
bool SecretServiceHQ::m_PlayerNearHQ = false;
bool SecretServiceHQ::m_RecruitmentOpen = false;

static int s_NearTimer = 0;
static int s_MarkerRetryTimer = 0;
static int s_MarkerAttempts = 0;
static bool s_RecruitPromptShown = false;

void SecretServiceHQ::Init()
{
    Log::Info("SecretServiceHQ::Init()");
    m_Initialized = true;
    m_MarkerHandle = 0;
    m_SphereHandle = 0;
}

void SecretServiceHQ::Update(int dt)
{
    if (!m_Initialized) return;
    if (!Mod::m_HasCleoInitialized) return;

    // Retry marker creation if first attempt failed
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

    if (m_PlayerNearHQ)
    {
        s_NearTimer += dt;

        if (s_NearTimer > 1200)
        {
            if (!Mod::m_IsAgent && !m_RecruitmentOpen)
            {
                OpenRecruitmentMenu();
            }
            s_NearTimer = 0;
        }
    }
    else
    {
        s_NearTimer = 0;
        m_RecruitmentOpen = false;
        s_RecruitPromptShown = false;
    }
}

void SecretServiceHQ::Draw()
{
}

void SecretServiceHQ::CreateMarker()
{
    // Android CLEO handles are often large (e.g. 131072). Accept any non-zero.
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

void SecretServiceHQ::OpenRecruitmentMenu()
{
    if (Mod::m_IsAgent)
    {
        if (!s_RecruitPromptShown)
        {
            CleoFunctions::SHOW_TEXT_BOX("HELP16"); // generic help box — visible proof
            Menu::ShowNotification("Already a Secret Service agent.");
            s_RecruitPromptShown = true;
        }
        return;
    }

    m_RecruitmentOpen = true;
    s_RecruitPromptShown = true;

    // Visible feedback (game is fully up — ScriptCommand is safe)
    CleoFunctions::SHOW_TEXT_BOX("HELP16");
    Menu::ShowNotification("SECRET SERVICE HQ — joining as Junior Agent...");

    // Skeleton: no real touch UI yet, so join immediately when standing in the marker
    // (same moment Danilo would open a PD menu). Player can toggle duty from main menu later.
    Mod::JoinAgency();
    Log::Info("Recruitment: auto-joined at HQ (menu draw still stubbed)");
}
