#pragma once

#include <string>

struct Vec3
{
    float x, y, z;
};

enum class RecruitState
{
    None,
    WaitingChoice,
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
    static int m_LogoObject;       // 3D prop handle at HQ
    static int m_LogoModelId;      // model ID (vanilla or custom DFF)
    static bool m_PlayerNearHQ;
    static bool m_RecruitmentOpen;
    static RecruitState m_RecruitState;

    static void Init();
    static void Update(int dt);
    static void Draw();

    static void CreateMarker();
    static void CreateLogoObject();
    static void RemoveMarker();
    static void RemoveLogoObject();
    static bool IsPlayerNearHQ();
    static void OpenRecruitmentPrompt();
    static void AcceptRecruitment();
    static void DeclineRecruitment();
    static bool IsWaitingForRecruitChoice();
};
