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

    // Combined native/CLEO touch state and independent source state.
    static bool m_TouchDown;
    static bool m_PrevTouchDown;
    static bool m_TouchReleased;
    static bool m_CleoTouchDown;
    static float m_TouchX;
    static float m_TouchY;
};
