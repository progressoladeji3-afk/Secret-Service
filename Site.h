#pragma once

// Clears the ground for the headquarters: hides the Lil' Probe'Inn and its
// saucer sign, closes its doorway, and removes markers that earlier versions
// left in the save game at City Hall and on the beach.
namespace Site
{
    void Install(void* hGTASA);
    void Update(int dt);
}
