#pragma once

// The headquarters compound on Los Santos beach: three custom models
// (grounds, building, reception wall) placed by the mod itself.
// Local frame: origin at the middle of the main gate, +y goes into the compound.
class Compound
{
public:
    static void Init();
    static void Update(int dt);
    static void MoveHere();                    // rebuilds it in front of CJ
    static void SetModelTable(void** table);   // CModelInfo::ms_modelInfoPtrs
    static void World(float lx, float ly, float& x, float& y);
    static float Floor();
    static float Heading();
    static void Door(float& x, float& y, float& z);
    static bool Built();                       // the models are standing
    static int Revision();                     // changes when the site moves
};
