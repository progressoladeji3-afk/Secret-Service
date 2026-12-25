#include "Input.h"
#include "Log.h"

// GTA SA Android touch API and raw-state fallbacks declared in main.cpp.
struct CVector2D { float x, y; };
extern CVector2D *m_vecCachedPos;
extern bool *CTouchInterface_m_bTouchDown;
extern CVector2D (*TouchGetPosition)(int touchIndex);
extern bool (*TouchIsDown)(int touchIndex);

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

    // Prefer the game's public touch accessors. They select the active touch
    // index explicitly instead of assuming the first global cache entry.
    if (TouchGetPosition)
    {
        const CVector2D pos = TouchGetPosition(0);
        m_TouchX = pos.x;
        m_TouchY = pos.y;
    }
    else if (m_vecCachedPos)
    {
        m_TouchX = m_vecCachedPos->x;
        m_TouchY = m_vecCachedPos->y;
    }

    bool nativeDown = false;
    if (TouchIsDown)
        nativeDown = TouchIsDown(0);
    else if (CTouchInterface_m_bTouchDown)
        nativeDown = CTouchInterface_m_bTouchDown[0];

    // CLEO input is an independent source; never use the combined output
    // as its own fallback or a press can become stuck.
    const bool down = nativeDown || m_CleoTouchDown;

    if (m_PrevTouchDown && !down)
        m_TouchReleased = true;

    if (down != m_TouchDown)
    {
        Log::Info(std::string("Touch state: ") + (down ? "DOWN" : "UP") +
                  " native=" + (nativeDown ? "1" : "0") +
                  " cleo=" + (m_CleoTouchDown ? "1" : "0") +
                  " pos=(" + std::to_string(m_TouchX) + "," + std::to_string(m_TouchY) + ")");
    }

    m_TouchDown = down;
    m_PrevTouchDown = down;
}

void Input::SetTouchState(int touchId, bool down)
{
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
