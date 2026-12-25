#pragma once

#include <string>
#include <vector>
#include <functional>

struct MenuItem
{
    std::string label;
    std::function<void()> onClick;
    bool enabled = true;
};

enum class MenuState
{
    Closed,
    Main,
    Recruitment,
    Career,
    Assignments,
    Notification
};

class Menu
{
public:
    static MenuState m_State;
    static std::vector<MenuItem> m_Items;
    static std::string m_NotificationText;
    static int m_NotificationTimer;
    static bool m_Visible;

    // Screen layout (will be scaled later)
    static float m_MenuX;
    static float m_MenuY;
    static float m_ItemWidth;
    static float m_ItemHeight;

    static void Init();
    static void Update(int dt);
    static void Draw();

    static void OpenMain();
    static void OpenRecruitment();
    static void OpenCareer();
    static void Close();
    static void ShowNotification(const std::string& text, int durationMs = 3000);

private:
    static void BuildMainItems();
    static void BuildRecruitmentItems();
    static void BuildCareerItems();
    static void HandleTouch();
};
