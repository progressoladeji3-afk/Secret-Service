#pragma once

// A relaxed seated pose (hands resting) that stays on the chair. The resting
// animations sit differently from the office one, so each person is measured
// and moved until the hips are where the office pose had them.
namespace Sit
{
    void Install(void* hGTASA);
    void Relax(int handle, const char* anim, const char* ifp); // after CleoFunctions::SEAT
    void Forget(int handle);
    void Update(int dt);
}
