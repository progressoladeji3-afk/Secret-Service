#include "Input.h"

// Declared in main.cpp
struct CVector2D { float x, y; };
extern CVector2D *m_vecCachedPos;

bool Input::m_TouchDown = false;
bool Input::m_PrevTouchDown = false;
bool Input::m_TouchReleased = false;
float Input::m_TouchX = 0.0f;
float Input::m_TouchY = 0.0f;

void Input::Update(int dt)
{
    m_TouchReleased = false;

    // Read current touch position from game
    if (m_vecCachedPos)
    {
        m_TouchX = m_vecCachedPos->x;
        m_TouchY = m_vecCachedPos->y;
    }

    // Detect release (was down, now up)
    if (m_PrevTouchDown && !m_TouchDown)
    {
        m_TouchReleased = true;
    }

    m_PrevTouchDown = m_TouchDown;
}

void Input::SetTouchState(int touchId, bool down)
{
    // We only care about primary touch for menu for now
    if (touchId == 0 || touchId == 1)
    {
        m_TouchDown = down;
    }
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
