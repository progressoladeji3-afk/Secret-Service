#pragma once

#include <string>

// Radio dispatch and the field assignment.
class Ops
{
public:
    static void Update(int dt);
    static void Draw();                       // radio window and objective strip
    static bool IsTouching();                 // a finger is on the radio window
    static bool HasAssignment();
    static bool OnSite();                     // agents should be at the job site
    static int Intruder();                    // handle of the stranger, or 0
    static bool WindowOpen();                 // the radio window is showing
    static const char* Objective();
    static std::string Status();
};
