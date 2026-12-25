#pragma once

class Input
{
public:
    static void Update(int dt);

    static bool WasTouchJustReleased();
    static float GetTouchX();
    static float GetTouchY();

    // Internal state
    static bool m_TouchDown;
    static bool m_TouchReleased;
    static float m_TouchX;
    static float m_TouchY;
};
