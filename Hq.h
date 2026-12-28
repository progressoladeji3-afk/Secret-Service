#pragma once

// City Hall outside: three service vehicles parked at the foot of the steps.
// The emblem, lettering and flags are part of the City Hall model itself.
class Hq
{
public:
    static void Init();
    static void Update(int dt);
    static void PlaceNext(); // saves CJ's spot and facing: next car, or the desk when inside
};
