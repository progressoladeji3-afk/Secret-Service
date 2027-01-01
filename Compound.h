#pragma once

// The headquarters compound on Los Santos beach: grounds and building are
// placed by secretservice.ipl, the reception wall by the mod.
// Local frame: origin at the middle of the main gate, +y goes into the compound.
class Compound
{
public:
    static void Init();
    static void Update(int dt);
    static void MoveHere();                    // only explains that the site is fixed
    static void SetModelTable(void** table);   // CModelInfo::ms_modelInfoPtrs
    static void World(float lx, float ly, float& x, float& y);
    static void Spot(float mx, float my, float& x, float& y);  // metres from the gate to world
    static void Local(float x, float y, float& mx, float& my); // and back
    static float Floor();
    static float Heading();
    static void Door(float& x, float& y, float& z);
    static bool DoorOpen();                    // the glass entrance stands open
    static bool Built();                       // the models are installed
    static int Revision();                     // constant: the site is fixed
};
