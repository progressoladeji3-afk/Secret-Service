#pragma once

#include <string>

enum class MenuState
{
    Closed,
    Main,           // CAREER COMMAND hub
    Recruitment,    // RECRUITMENT CENTER
    Profile,        // CAREER PROFILE
    Assignment,     // ACTIVE ASSIGNMENT
    Radio,          // RADIO & DISPATCH
    DeptServices,   // DEPARTMENT SERVICES
    AgentCommands,  // AGENT COMMANDS
    Notification
};

class Menu
{
public:
    static MenuState m_State;
    static bool m_Visible;
    static std::string m_NotificationText;
    static int m_NotificationTimer;

    static void Init();
    static void Update(int dt);
    static void Draw();

    // Screens (match mockup)
    static void OpenMain();           // CAREER COMMAND
    static void OpenRecruitment();    // RECRUITMENT CENTER
    static void OpenProfile();        // CAREER PROFILE
    static void OpenAssignment();     // ACTIVE ASSIGNMENT
    static void OpenRadio();          // RADIO & DISPATCH
    static void OpenDeptServices();   // DEPARTMENT SERVICES
    static void OpenAgentCommands();  // AGENT COMMANDS

    static void Close();
    static void ShowNotification(const std::string& text, int durationMs = 3000);

    // Back-compat alias
    static void OpenCareer() { OpenProfile(); }

private:
    static void CloseActiveWindow();
};
