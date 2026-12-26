#pragma once

class Input
{
public:
    static void Update(int dt);

    static void SetTouchState(int touchId, bool down);
    static bool WasTouchJustReleased();
    static bool IsTouchDown();
    static float GetTouchX();
    static float GetTouchY();
    // Touch position in the same coordinates the menu is drawn in.
    static void GetTouchMenu(float& x, float& y);

    // Internal state
    static bool m_TouchDown;
    static bool m_PrevTouchDown;
    static bool m_TouchReleased;
    static float m_TouchX;
    static float m_TouchY;
};
