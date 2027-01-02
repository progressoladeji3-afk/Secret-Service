#pragma once

// The service fleet parked in the headquarters yard.
class Hq
{
public:
    static void Init();
    static void Update(int dt);
    static bool CarNear(float x, float y, float range); // a car on the move, for the gate
    static void PlaceNext(); // moves the headquarters, or the desk when inside
};
