#pragma once

class Mod
{
public:
    static unsigned int m_TimePassed;
    static bool m_Enabled;          // Agent is on duty
    static bool m_IsAgent;          // Has joined the Secret Service
    static bool m_DevMode;
    static bool m_HasCleoInitialized; // Danilo pattern: true after first PLAYER_DEFINED

    static void Init();
    static void Update(int dt);
    static void Draw();
    static void CleoInit();         // Called once when player is defined (safe CLEO time)

    static void ToggleDuty(bool onDuty);
    static void JoinAgency();
    static void WearSuit();
    static void PreviewNextKit(); // testing: see each rank's uniform and guns          // dresses CJ on the next game update
    static void ShowCredits();
};
