#include "CleoFunctions.h"
#include <cmath>

// These will call the real CLEO opcodes once fully wired.
// For now they return safe defaults so the rest of the mod compiles and runs.

bool CleoFunctions::PLAYER_DEFINED(int playerId)
{
    // TODO: 0A2D or equivalent
    return true; // assume player exists after game start
}

int CleoFunctions::GET_PLAYER_ACTOR(int playerId)
{
    // TODO: 01F5
    return -1;
}

void CleoFunctions::GET_CHAR_COORDINATES(int charHandle, float* x, float* y, float* z)
{
    // TODO: 00A0
    if (x) *x = 0.0f;
    if (y) *y = 0.0f;
    if (z) *z = 0.0f;
}

CVector CleoFunctions::GET_PLAYER_POSITION()
{
    CVector pos = {0, 0, 0};
    int actor = GET_PLAYER_ACTOR(0);
    if (actor > 0)
        GET_CHAR_COORDINATES(actor, &pos.x, &pos.y, &pos.z);
    return pos;
}

float CleoFunctions::DISTANCE_BETWEEN_POINTS(float x1, float y1, float z1, float x2, float y2, float z2)
{
    float dx = x2 - x1;
    float dy = y2 - y1;
    float dz = z2 - z1;
    return sqrtf(dx*dx + dy*dy + dz*dz);
}

void CleoFunctions::SHOW_TEXT_BOX(const char* gxt)
{
    // TODO: 00BA
}

void CleoFunctions::PRINT_HELP(const char* text)
{
    // TODO
}
