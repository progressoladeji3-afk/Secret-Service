#pragma once

#include <string>

// Simple 3D position
struct Vec3
{
    float x, y, z;
};

class SecretServiceHQ
{
public:
    static bool m_Initialized;
    static Vec3 m_HQPosition;          // Main HQ location (LS City Hall)
    static int m_MarkerHandle;         // map blip handle
    static int m_SphereHandle;         // red checkpoint sphere
    static bool m_PlayerNearHQ;
    static bool m_RecruitmentOpen;

    static void Init();
    static void Update(int dt);
    static void Draw();

    static void CreateMarker();
    static void RemoveMarker();
    static bool IsPlayerNearHQ();
    static void OpenRecruitmentMenu();
};
