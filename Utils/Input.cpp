#include "Input.h"

// These will later read from CTouchInterface::m_vecCachedPos
// and Android touch state via AML/CLEO.

bool Input::m_TouchDown = false;
bool Input::m_TouchReleased = false;
float Input::m_TouchX = 0.0f;
float Input::m_TouchY = 0.0f;

void Input::Update(int dt)
{
    // Placeholder - real implementation will sample touch state each frame
    m_TouchReleased = false;

    // Example future logic:
    // if (was down last frame and now up) -> m_TouchReleased = true;
}

bool Input::WasTouchJustReleased()
{
    return m_TouchReleased;
}

float Input::GetTouchX()
{
    return m_TouchX;
}

float Input::GetTouchY()
{
    return m_TouchY;
}
