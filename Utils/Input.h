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

    // Measures the menu scale from what is really drawn on screen.
    static void InstallScaleProbe(void* drawRectAddr);
    static void BeginScaleProbe();
    static void EndScaleProbe(float unitsW, float unitsH);
    static void GetScaleInfo(float& sx, float& sy, bool& measured);

    // Stops the game from using swipes for the camera or walking while the menu is in use.
    static void InstallGameTouchBlock(void* lookTouched, void* lookHeld, void* moveTouched);
    static void SetGameTouchBlocked(bool blocked);

    // Internal state
    static bool m_TouchDown;
    static bool m_PrevTouchDown;
    static bool m_TouchReleased;
    static float m_TouchX;
    static float m_TouchY;
};
