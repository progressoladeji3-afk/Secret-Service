#include "SecretServiceHQ.h"
#include "Mod.h"
#include "AgentProfile.h"
#include "Menu/Menu.h"
#include "Utils/Log.h"
#include "Utils/CleoFunctions.h"

bool SecretServiceHQ::m_Initialized = false;
Vec3 SecretServiceHQ::m_HQPosition = { 1544.0f, -1675.0f, 13.5f }; // Near LSPD (placeholder - will be refined)
int SecretServiceHQ::m_MarkerHandle = 0;
bool SecretServiceHQ::m_PlayerNearHQ = false;
bool SecretServiceHQ::m_RecruitmentOpen = false;

void SecretServiceHQ::Init()
{
    Log::Info("SecretServiceHQ::Init()");
    m_Initialized = true;

    // Marker will be created once CLEO is fully ready
    // For now we just store the position
}

void SecretServiceHQ::Update(int dt)
{
    if (!m_Initialized) return;

    m_PlayerNearHQ = IsPlayerNearHQ();

    // Auto-open recruitment if player is near and not yet an agent
    if (m_PlayerNearHQ && !Mod::m_IsAgent && !m_RecruitmentOpen)
    {
        // Small delay / confirmation will be handled by menu
        // For skeleton we just detect proximity
    }
}

void SecretServiceHQ::Draw()
{
    if (!m_Initialized) return;

    // Later: draw 3D world text "SECRET SERVICE HQ" above the marker
    // using CLEO / native drawing when available
}

void SecretServiceHQ::CreateMarker()
{
    // Placeholder - will use CLEO CREATE_SPHERE or pickup later
    Log::Info("HQ marker created at " + std::to_string(m_HQPosition.x) + ", " +
              std::to_string(m_HQPosition.y) + ", " + std::to_string(m_HQPosition.z));
}

void SecretServiceHQ::RemoveMarker()
{
    m_MarkerHandle = 0;
}

bool SecretServiceHQ::IsPlayerNearHQ()
{
    // Placeholder - real distance check will use CLEO GET_CHAR_COORDINATES
    // and DistanceBetweenPoints once CleoFunctions is fully wired
    return false;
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
}
