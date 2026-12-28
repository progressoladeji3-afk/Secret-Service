#pragma once
#include "mod/amlmod.h"

// The headquarters lobby: one of the game's own government office interiors,
// entered through the marker at the headquarters door.
class Interior
{
public:
    static void Init();
    static void Update(int dt);
    static bool Inside();
    static void ReceptionPoint(float& x, float& y, float& z);  // where CJ stands to be served
    static void ReceptionistPoint(float& x, float& y, float& z, float& heading);
    static void PlaceReception(); // moves the desk to where CJ is standing
};
