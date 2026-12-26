#pragma once

// Matches MenuVSL's menu/IScreenButton.h. MenuVSL handles the touch:
// onClick runs when the finger is lifted over the button.
// m_Position is the CENTRE of the button, in screen pixels.

#include <string>
#include <functional>
#include "SimpleGTA.h"

class IScreenButton {
public:
    CVector2D m_Position = CVector2D(200, 200);
    CVector2D m_Size = CVector2D(50, 50);
    std::string m_Text = "";

    std::function<void()> onClick;

    virtual void SetToBeRemoved() = 0;
};
