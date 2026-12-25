#include "CleoFunctions.h"
#include "Log.h"
#include <cmath>

// SAUtils (already loaded in main.cpp)
#include "isautils.h"
extern ISAUtils* sautils;

// ---------- Opcode definitions (same style as Danilo) ----------
static DEFOPCODE(0256, PLAYER_DEFINED, i);           // 0256: player $PLAYER_CHAR defined
static DEFOPCODE(01F5, GET_PLAYER_ACTOR, iv);        // 01F5: $PLAYER_ACTOR = get_player_actor $PLAYER_CHAR
static DEFOPCODE(00A0, GET_CHAR_COORDINATES, ivvv);  // 00A0: store_coords ...
static DEFOPCODE(03E5, SHOW_TEXT_BOX, s);            // 03E5: show_text_box 'XXXX'
static DEFOPCODE(03BC, CREATE_SPHERE, ffffv);        // 03BC: create_sphere
static DEFOPCODE(03BD, DESTROY_SPHERE, i);           // 03BD: destroy_sphere
static DEFOPCODE(0167, CREATE_MARKER_AT, fffiiv);    // 0167: create_marker_at
static DEFOPCODE(0164, DISABLE_MARKER, i);           // 0164: disable_marker

// ---------------------------------------------------------------

bool CleoFunctions::PLAYER_DEFINED(int playerId)
{
    if (!sautils) return true; // safe fallback
    return sautils->ScriptCommand(&scm_PLAYER_DEFINED, playerId);
}

int CleoFunctions::GET_PLAYER_ACTOR(int playerId)
{
    if (!sautils) return -1;
    int actor = -1;
    sautils->ScriptCommand(&scm_GET_PLAYER_ACTOR, playerId, &actor);
    return actor;
}

void CleoFunctions::GET_CHAR_COORDINATES(int charHandle, float* x, float* y, float* z)
{
    if (!sautils || charHandle <= 0)
    {
        if (x) *x = 0.0f;
        if (y) *y = 0.0f;
        if (z) *z = 0.0f;
        return;
    }
    sautils->ScriptCommand(&scm_GET_CHAR_COORDINATES, charHandle, x, y, z);
}

CVector CleoFunctions::GET_PLAYER_POSITION()
{
    CVector pos = {0.0f, 0.0f, 0.0f};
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
    if (!sautils || !gxt) return;
    sautils->ScriptCommand(&scm_SHOW_TEXT_BOX, gxt);
}

void CleoFunctions::PRINT_HELP(const char* text)
{
    // For now we just log it. Later we can add a proper help box.
    Log::Info(std::string("HELP: ") + (text ? text : ""));
}

int CleoFunctions::CREATE_SPHERE(float x, float y, float z, float radius)
{
    if (!sautils) return 0;
    int handle = 0;
    sautils->ScriptCommand(&scm_CREATE_SPHERE, x, y, z, radius, &handle);
    return handle;
}

void CleoFunctions::DESTROY_SPHERE(int sphere)
{
    if (!sautils || sphere == 0) return;
    sautils->ScriptCommand(&scm_DESTROY_SPHERE, sphere);
}

int CleoFunctions::CREATE_MARKER_AT(float x, float y, float z, int color, int display)
{
    if (!sautils) return 0;
    int blip = 0;
    sautils->ScriptCommand(&scm_CREATE_MARKER_AT, x, y, z, color, display, &blip);
    return blip;
}

void CleoFunctions::DISABLE_MARKER(int blip)
{
    if (!sautils || blip == 0) return;
    sautils->ScriptCommand(&scm_DISABLE_MARKER, blip);
}
