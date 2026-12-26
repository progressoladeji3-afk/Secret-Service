#include "Input.h"

// Declared in main.cpp (same pattern as Danilo MenuVSL)
struct CVector2D { float x, y; };
extern CVector2D *m_vecCachedPos;
extern bool *CTouchInterface_m_bTouchDown;
extern int (*ScreenGetWidth)();
extern int (*ScreenGetHeight)();

bool Input::m_TouchDown = false;
bool Input::m_PrevTouchDown = false;
bool Input::m_TouchReleased = false;
float Input::m_TouchX = 0.0f;
float Input::m_TouchY = 0.0f;

void Input::Update(int dt)
{
    m_TouchReleased = false;

    // Position from game touch cache
    if (m_vecCachedPos)
    {
        int sw = ScreenGetWidth ? ScreenGetWidth() : 0;
        int sh = ScreenGetHeight ? ScreenGetHeight() : 0;
        m_TouchX = sw > 0 ? m_vecCachedPos->x * (1080.0f / sw) : m_vecCachedPos->x;
        m_TouchY = sh > 0 ? m_vecCachedPos->y * (580.0f / sh) : m_vecCachedPos->y;
    }

    // Pressed state from game (Danilo style)
    bool down = false;
    if (CTouchInterface_m_bTouchDown)
        down = *CTouchInterface_m_bTouchDown;
    else
        down = m_TouchDown; // fallback if only CLEO SS_SEND_TOUCH is used

    if (m_PrevTouchDown && !down)
        m_TouchReleased = true;

    m_TouchDown = down;
    m_PrevTouchDown = down;
}

void Input::SetTouchState(int touchId, bool down)
{
    // CLEO opcode path (optional)
    if (touchId == 0 || touchId == 1)
        m_TouchDown = down;
}

bool Input::WasTouchJustReleased()
{
    return m_TouchReleased;
}

bool Input::IsTouchDown()
{
    return m_TouchDown;
}

float Input::GetTouchX()
{
    return m_TouchX;
}

float Input::GetTouchY()
{
    return m_TouchY;
}
