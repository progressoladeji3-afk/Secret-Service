#pragma once
#include "mod/amlmod.h"

// Inside the headquarters building itself: the reception marker and the things
// CJ can use. Positions are "building metres" from the main gate (see
// Compound::Spot), matching the models built for secretservice.ipl.
class Interior
{
public:
    static constexpr float UPSTAIRS = 4.34f; // height of the first floor
    static void Init();
    static void Update(int dt);
    static bool Inside();
    static void ReceptionPoint(float& x, float& y, float& z);  // where CJ stands to be served
    static void ReceptionistPoint(float& x, float& y, float& z, float& heading);
};
