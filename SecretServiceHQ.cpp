#include "SecretServiceHQ.h"
#include "Mod.h"
#include "AgentProfile.h"
#include "Menu/Menu.h"
#include "Utils/Log.h"
#include "Utils/CleoFunctions.h"

bool SecretServiceHQ::m_Initialized = false;
Vec3 SecretServiceHQ::m_HQPosition = { 1544.0f, -1675.0f, 13.5f }; // Near LSPD (placeholder)
int SecretServiceHQ::m_MarkerHandle = 0;
bool SecretServiceHQ::m_PlayerNearHQ = false;
bool SecretServiceHQ::m_RecruitmentOpen = false;

static int s_NearTimer = 0;

void SecretServiceHQ::Init()
{
    Log::Info("SecretServiceHQ::Init()");
    m_Initialized = true;
    CreateMarker();
}

void SecretServiceHQ::Update(int dt)
{
    if (!m_Initialized) return;

    bool wasNear = m_PlayerNearHQ;
    m_PlayerNearHQ = IsPlayerNearHQ();

    if (m_PlayerNearHQ)
    {
        s_NearTimer += dt;

        // After standing near HQ for 1.5 seconds, offer recruitment or open menu
        if (s_NearTimer > 1500)
        {
            if (!Mod::m_IsAgent && !m_RecruitmentOpen)
            {
                OpenRecruitmentMenu();
            }
            else if (Mod::m_IsAgent && Menu::m_State == MenuState::Closed)
            {
                // Optional: auto-show a small "Enter HQ" prompt later
            }
            s_NearTimer = 0; // reset so it doesn't spam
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
    if (!m_Initialized) return;

    // Future: draw 3D world text "SECRET SERVICE HQ" when player is within 50m
}

void SecretServiceHQ::CreateMarker()
{
    // Future: CLEO create_sphere / pickup at m_HQPosition
    Log::Info("HQ marker position set: " +
              std::to_string(m_HQPosition.x) + ", " +
              std::to_string(m_HQPosition.y) + ", " +
              std::to_string(m_HQPosition.z));
}

void SecretServiceHQ::RemoveMarker()
{
    m_MarkerHandle = 0;
}

bool SecretServiceHQ::IsPlayerNearHQ()
{
    if (!CleoFunctions::PLAYER_DEFINED(0))
        return false;

    CVector playerPos = CleoFunctions::GET_PLAYER_POSITION();
    float dist = CleoFunctions::DISTANCE_BETWEEN_POINTS(
        playerPos.x, playerPos.y, playerPos.z,
        m_HQPosition.x, m_HQPosition.y, m_HQPosition.z
    );

    return dist < 5.0f; // within 5 metres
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
