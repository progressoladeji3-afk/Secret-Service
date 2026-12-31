#pragma once
#include "mod/amlmod.h"

// The headquarters interior: the mod's own lobby and rooms, placed high above
// the headquarters by secretservice.ipl and reached through its glass doors.
class Interior
{
public:
    static constexpr int AREA = 3;
    static constexpr float X = -86.0f, Y = 1379.0f, Z = 1500.0f; // must match the ipl
    static void Init();
    static void Update(int dt);
    static bool Inside();
    static void ReceptionPoint(float& x, float& y, float& z);  // where CJ stands to be served
    static void ReceptionistPoint(float& x, float& y, float& z, float& heading);
};
