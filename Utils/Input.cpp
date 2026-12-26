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
bool Input::m_ExternalTouchDown = false;
float Input::m_TouchX = 0.0f;
float Input::m_TouchY = 0.0f;

void Input::Update(int dt)
{
    (void)dt;
    m_TouchReleased = false;

    // Read the game's latest cached touch position and convert it to
    // the same 1080x580 fixed coordinate space used by the custom menu.
    if (m_vecCachedPos)
    {
        int sw = ScreenGetWidth ? ScreenGetWidth() : 0;
        int sh = ScreenGetHeight ? ScreenGetHeight() : 0;
        m_TouchX = sw > 0 ? m_vecCachedPos->x * (1080.0f / sw) : m_vecCachedPos->x;
        m_TouchY = sh > 0 ? m_vecCachedPos->y * (580.0f / sh) : m_vecCachedPos->y;
    }

    // Keep the native game touch state and CLEO-injected state separate.
    // Previously the native value overwrote m_TouchDown every frame, which
    // made SS_SEND_TOUCH ineffective whenever the native symbol resolved.
    const bool gameDown = CTouchInterface_m_bTouchDown
        ? *CTouchInterface_m_bTouchDown
        : false;
    const bool down = gameDown || m_ExternalTouchDown;

    if (m_PrevTouchDown && !down)
        m_TouchReleased = true;

    m_TouchDown = down;
    m_PrevTouchDown = down;
}

void Input::SetTouchState(int touchId, bool down)
{
    // CLEO opcode path; do not let the next native poll erase this state.
    if (touchId == 0 || touchId == 1)
        m_ExternalTouchDown = down;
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
