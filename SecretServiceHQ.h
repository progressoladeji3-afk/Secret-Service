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
    Reviewing,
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

    // Danilo ModPolicia duty style: floating/spinning pickup (model 1210)
    static int m_DutyPickup;
    static int m_PickupModelId;   // default 1210 = same as ModPolicia duty

    static bool m_PlayerNearHQ;
    static bool m_RecruitmentOpen;
    static RecruitState m_RecruitState;

    static void Init();
    static void Update(int dt);
    static void Draw();

    static void CreateMarker();
    static void DestroyDutyPickup();
    static void RemoveMarker();
    static void MoveMarker();   // after the headquarters moves
    static bool IsPlayerNearHQ();
    static void OpenRecruitmentPrompt();
    static void AcceptRecruitment();
    static void SubmitApplication();
    static void DeclineRecruitment();
    static bool IsWaitingForRecruitChoice();
};
