#include "Input.h"

// Declared in main.cpp (same pattern as Danilo MenuVSL)
struct CVector2D { float x, y; };
extern CVector2D *m_vecCachedPos;
extern bool *CTouchInterface_m_bTouchDown;

bool Input::m_TouchDown = false;
bool Input::m_PrevTouchDown = false;
bool Input::m_TouchReleased = false;
float Input::m_TouchX = 0.0f;
float Input::m_TouchY = 0.0f;

void Input::Update(int dt)
{
    m_TouchReleased = false;

    // Pressed state from game (Danilo style)
    bool down = false;
    if (CTouchInterface_m_bTouchDown)
        down = *CTouchInterface_m_bTouchDown;
    else
        down = m_TouchDown; // fallback if only CLEO SS_SEND_TOUCH is used

    // Only read the position while the finger is down, so that on release
    // we keep the last real position even if the game clears its cache.
    if (down && m_vecCachedPos)
    {
        m_TouchX = m_vecCachedPos->x;
        m_TouchY = m_vecCachedPos->y;
    }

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
