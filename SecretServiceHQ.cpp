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

// ---------------------------------------------------------------------------
// Init runs during OnModLoad. MUST NOT create spheres/markers here.
// Danilo creates PD markers only during Update when the world is ready.
// ---------------------------------------------------------------------------
void SecretServiceHQ::Init()
{
    Log::Info("SecretServiceHQ::Init()");
    m_Initialized = true;
    m_MarkerHandle = 0;
    m_SphereHandle = 0;
    // CreateMarker is called from Mod::CleoInit() after PLAYER_DEFINED
}

void SecretServiceHQ::Update(int dt)
{
    if (!m_Initialized) return;

    // Only touch CLEO after the shared CleoInit gate has passed
    if (!Mod::m_HasCleoInitialized) return;

    // Retry marker creation a few times if the first attempt failed
    // (world/script engine can still be settling right after load)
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

        if (s_NearTimer > 1500)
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
    }
}

void SecretServiceHQ::Draw()
{
    // Marker/sphere are world objects; 2D label later
}

void SecretServiceHQ::CreateMarker()
{
    // Red checkpoint sphere + map blip at City Hall
    // Reject 0 and garbage values (e.g. 65536) that mean the create failed

    if (m_SphereHandle == 0)
    {
        int h = CleoFunctions::CREATE_SPHERE(
            m_HQPosition.x, m_HQPosition.y, m_HQPosition.z, 1.5f);
        Log::Info("HQ sphere handle (raw): " + std::to_string(h));
        if (h > 0 && h < 30000)
            m_SphereHandle = h;
        else
            Log::Error("HQ sphere create failed or returned invalid handle");
    }

    if (m_MarkerHandle == 0)
    {
        // color 0 = red-ish, display 3 = both map + arrow (typical SA values)
        int h = CleoFunctions::CREATE_MARKER_AT(
            m_HQPosition.x, m_HQPosition.y, m_HQPosition.z, 0, 3);
        Log::Info("HQ blip handle (raw): " + std::to_string(h));
        if (h > 0 && h < 30000)
            m_MarkerHandle = h;
        else
            Log::Error("HQ blip create failed or returned invalid handle");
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

    // If we got zeros, SAUtils/opcodes likely failed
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
        Menu::ShowNotification("You are already a Secret Service agent.");
        return;
    }

    m_RecruitmentOpen = true;
    Menu::OpenRecruitment();
    Log::Info("Recruitment menu opened");
}
