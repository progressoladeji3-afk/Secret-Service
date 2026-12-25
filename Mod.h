#pragma once

class Mod
{
public:
    static unsigned int m_TimePassed;
    static bool m_Enabled;          // Agent is on duty
    static bool m_IsAgent;          // Has joined the Secret Service
    static bool m_DevMode;

    static void Init();
    static void Update(int dt);
    static void Draw();

    static void ToggleDuty(bool onDuty);
    static void JoinAgency();
    static void ShowCredits();
};
