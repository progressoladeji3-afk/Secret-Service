#include "Input.h"

// Declared in main.cpp (same pattern as Danilo MenuVSL)
struct CVector2D { float x, y; };
extern CVector2D *m_vecCachedPos;
extern bool *CTouchInterface_m_bTouchDown;

bool Input::m_TouchDown = false;
bool Input::m_PrevTouchDown = false;
bool Input::m_TouchReleased = false;
bool Input::m_CleoTouchDown = false;
float Input::m_TouchX = 0.0f;
float Input::m_TouchY = 0.0f;

void Input::Update(int dt)
{
    (void)dt;
    m_TouchReleased = false;

    // Keep the game's cached touch coordinates in the same raw screen space
    // used by MenuVSL's Input::GetTouchPos().
    if (m_vecCachedPos)
    {
        m_TouchX = m_vecCachedPos->x;
        m_TouchY = m_vecCachedPos->y;
    }

    // Do not use m_TouchDown as the fallback source: it is the combined output
    // of this function and would make a previous press impossible to release.
    // Keep the CLEO opcode state independent and merge it with the native state.
    const bool nativeDown =
        (CTouchInterface_m_bTouchDown != nullptr) && *CTouchInterface_m_bTouchDown;
    const bool down = nativeDown || m_CleoTouchDown;

    if (m_PrevTouchDown && !down)
        m_TouchReleased = true;

    m_TouchDown = down;
    m_PrevTouchDown = down;
}

void Input::SetTouchState(int touchId, bool down)
{
    // CLEO opcode path; kept separate from the native game touch state.
    if (touchId == 0 || touchId == 1)
        m_CleoTouchDown = down;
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
