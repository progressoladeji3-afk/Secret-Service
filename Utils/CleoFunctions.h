#pragma once

// Thin wrappers around CLEO opcodes.
// Full implementations will be added as we need them
// (same style as Danilo's CleoFunctions).

class CleoFunctions
{
public:
    static bool PLAYER_DEFINED(int playerId);
    static int  GET_PLAYER_ACTOR(int playerId);
    // More will be added: CREATE_CAR, LOAD_MODEL, etc.
};
