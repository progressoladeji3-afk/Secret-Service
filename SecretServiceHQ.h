#pragma once

#include <string>

struct Vec3
{
    float x, y, z;
};

enum class RecruitState
{
    None,           // not recruiting
    WaitingChoice,  // prompt shown, waiting Accept or Decline
    Accepted,
    Declined
};

class SecretServiceHQ
{
public:
    static bool m_Initialized;
    static Vec3 m_HQPosition;
    static int m_MarkerHandle;
    static int m_SphereHandle;
    static bool m_PlayerNearHQ;
    static bool m_RecruitmentOpen;
    static RecruitState m_RecruitState;

    static void Init();
    static void Update(int dt);
    static void Draw();

    static void CreateMarker();
    static void RemoveMarker();
    static bool IsPlayerNearHQ();
    static void OpenRecruitmentPrompt();
    static void AcceptRecruitment();
    static void DeclineRecruitment();
    static bool IsWaitingForRecruitChoice();
};
