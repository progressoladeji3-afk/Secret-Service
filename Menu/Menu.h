#pragma once

#include <string>

enum class MenuState
{
    Closed,
    Main,
    Recruitment,
    Career,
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
    static void Draw(); // no-op when MenuVSL handles windows

    static void OpenMain();
    static void OpenRecruitment();
    static void OpenCareer();
    static void Close();
    static void ShowNotification(const std::string& text, int durationMs = 3000);

private:
    static void CloseActiveWindow();
};
