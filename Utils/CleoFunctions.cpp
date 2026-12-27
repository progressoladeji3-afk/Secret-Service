#include "CleoFunctions.h"
#include "Log.h"
#include <cmath>

#include "isautils.h"
extern ISAUtils* sautils;

static DEFOPCODE(0256, PLAYER_DEFINED, i);
static DEFOPCODE(01F5, GET_PLAYER_ACTOR, iv);
static DEFOPCODE(00A0, GET_CHAR_COORDINATES, ivvv);
static DEFOPCODE(03E5, SHOW_TEXT_BOX, s);
static DEFOPCODE(03BC, CREATE_SPHERE, ffffv);
static DEFOPCODE(03BD, DESTROY_SPHERE, i);
static DEFOPCODE(0167, CREATE_MARKER_AT, fffiiv);
static DEFOPCODE(0164, DISABLE_MARKER, i);
static DEFOPCODE(0A51, IS_WIDGET_PRESSED, i);

// CJ clothes
static DEFOPCODE(00DF, IS_CHAR_IN_ANY_CAR, i);
static DEFOPCODE(087B, GIVE_PLAYER_CLOTHES_BY_NAME, issi);
static DEFOPCODE(0784, GIVE_PLAYER_CLOTHES, iiii);
static DEFOPCODE(070D, BUILD_PLAYER_MODEL, i);

static DEFOPCODE(01B2, GIVE_WEAPON_TO_CHAR, iii);
static DEFOPCODE(035F, ADD_ARMOUR_TO_CHAR, ii);
static DEFOPCODE(018C, ADD_ONE_OFF_SOUND, fffi);

static DEFOPCODE(01F0, SET_MAX_WANTED_LEVEL, i);
static DEFOPCODE(0110, CLEAR_WANTED_LEVEL, i);
static DEFOPCODE(009A, CREATE_CHAR, iifffv);
static DEFOPCODE(009B, DELETE_CHAR, i);
static DEFOPCODE(056D, DOES_CHAR_EXIST, i);
static DEFOPCODE(0173, SET_CHAR_HEADING, if);
static DEFOPCODE(0350, SET_CHAR_STAY_IN_SAME_PLACE, ii);
static DEFOPCODE(02CE, GET_GROUND_Z, fffv);

// Models / objects
static DEFOPCODE(0247, REQUEST_MODEL, i);
static DEFOPCODE(0248, HAS_MODEL_LOADED, i);
static DEFOPCODE(0249, MARK_MODEL_AS_NO_LONGER_NEEDED, i);
static DEFOPCODE(0107, CREATE_OBJECT, ifffv);
static DEFOPCODE(0108, DELETE_OBJECT, i);
static DEFOPCODE(0177, SET_OBJECT_HEADING, if);
static DEFOPCODE(01BC, SET_OBJECT_COORDINATES, ifff);
static DEFOPCODE(04D9, FREEZE_OBJECT_POSITION, ib);

// Pickups (Danilo ModPolicia duty style)
static DEFOPCODE(0213, CREATE_PICKUP, iifffv); // 0213: $PICKUP = create_pickup 1210 type 6 at x y z
static DEFOPCODE(0215, DESTROY_PICKUP, i);     // 0215: destroy_pickup $PICKUP

bool CleoFunctions::PLAYER_DEFINED(int playerId)
{
    if (!sautils) return true;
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

bool CleoFunctions::IS_WIDGET_PRESSED(int widgetId)
{
    if (!sautils) return false;
    return sautils->ScriptCommand(&scm_IS_WIDGET_PRESSED, widgetId);
}

void CleoFunctions::REQUEST_MODEL(int modelId)
{
    if (!sautils || modelId <= 0) return;
    sautils->ScriptCommand(&scm_REQUEST_MODEL, modelId);
}

bool CleoFunctions::HAS_MODEL_LOADED(int modelId)
{
    if (!sautils || modelId <= 0) return false;
    return sautils->ScriptCommand(&scm_HAS_MODEL_LOADED, modelId);
}

bool CleoFunctions::MODEL_AVAILABLE(int modelId)
{
    return HAS_MODEL_LOADED(modelId);
}

void CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(int modelId)
{
    if (!sautils || modelId <= 0) return;
    sautils->ScriptCommand(&scm_MARK_MODEL_AS_NO_LONGER_NEEDED, modelId);
}

int CleoFunctions::CREATE_OBJECT(int modelId, float x, float y, float z)
{
    if (!sautils || modelId <= 0) return 0;
    int handle = 0;
    sautils->ScriptCommand(&scm_CREATE_OBJECT, modelId, x, y, z, &handle);
    return handle;
}

void CleoFunctions::DELETE_OBJECT(int objectHandle)
{
    if (!sautils || objectHandle == 0) return;
    sautils->ScriptCommand(&scm_DELETE_OBJECT, objectHandle);
}

void CleoFunctions::SET_OBJECT_HEADING(int objectHandle, float heading)
{
    if (!sautils || objectHandle == 0) return;
    sautils->ScriptCommand(&scm_SET_OBJECT_HEADING, objectHandle, heading);
}

void CleoFunctions::SET_OBJECT_COORDINATES(int objectHandle, float x, float y, float z)
{
    if (!sautils || objectHandle == 0) return;
    sautils->ScriptCommand(&scm_SET_OBJECT_COORDINATES, objectHandle, x, y, z);
}

void CleoFunctions::FREEZE_OBJECT_POSITION(int objectHandle, bool freeze)
{
    if (!sautils || objectHandle == 0) return;
    sautils->ScriptCommand(&scm_FREEZE_OBJECT_POSITION, objectHandle, freeze ? 1 : 0);
}

int CleoFunctions::CREATE_PICKUP(int modelId, int pickupType, float x, float y, float z)
{
    if (!sautils || modelId <= 0) return 0;
    int handle = 0;
    sautils->ScriptCommand(&scm_CREATE_PICKUP, modelId, pickupType, x, y, z, &handle);
    return handle;
}

void CleoFunctions::DESTROY_PICKUP(int pickupHandle)
{
    if (!sautils || pickupHandle == 0) return;
    sautils->ScriptCommand(&scm_DESTROY_PICKUP, pickupHandle);
}

// Uniform for the rank, always with black shades
void CleoFunctions::WEAR_OUTFIT(int playerId, const char* torsoTex, const char* torsoModel,
                                const char* legsTex, const char* legsModel,
                                const char* shoeTex, const char* shoeModel)
{
    if (!sautils) return;
    // Take off the necklace (13) and any hat or mask (16)
    sautils->ScriptCommand(&scm_GIVE_PLAYER_CLOTHES, playerId, 0, 0, 13);
    sautils->ScriptCommand(&scm_GIVE_PLAYER_CLOTHES, playerId, 0, 0, 16);

    struct Item { const char* texture; const char* model; int part; };
    const Item items[] = {
        { torsoTex,        torsoModel,  0 },
        { legsTex,         legsModel,   2 },
        { shoeTex,         shoeModel,   3 },
        { "glasses03dark", "glasses03", 15 },
    };
    for (const Item& item : items)
        sautils->ScriptCommand(&scm_GIVE_PLAYER_CLOTHES_BY_NAME, playerId,
                               item.texture, item.model, item.part);

    sautils->ScriptCommand(&scm_BUILD_PLAYER_MODEL, playerId);
}

void CleoFunctions::ADD_PLAYER_ARMOUR(int playerId, int amount)
{
    if (!sautils) return;
    int actor = GET_PLAYER_ACTOR(playerId);
    if (actor > 0) sautils->ScriptCommand(&scm_ADD_ARMOUR_TO_CHAR, actor, amount);
}

void CleoFunctions::GIVE_PLAYER_WEAPON(int playerId, int weapon, int ammo)
{
    if (!sautils) return;
    int actor = GET_PLAYER_ACTOR(playerId);
    if (actor > 0) sautils->ScriptCommand(&scm_GIVE_WEAPON_TO_CHAR, actor, weapon, ammo);
}

void CleoFunctions::PLAY_SOUND(int soundId)
{
    if (sautils) sautils->ScriptCommand(&scm_ADD_ONE_OFF_SOUND, 0.0f, 0.0f, 0.0f, soundId);
}

bool CleoFunctions::IS_PLAYER_IN_ANY_CAR(int playerId)
{
    if (!sautils) return false;
    int actor = GET_PLAYER_ACTOR(playerId);
    return actor > 0 && sautils->ScriptCommand(&scm_IS_CHAR_IN_ANY_CAR, actor);
}

void CleoFunctions::NO_POLICE(int playerId)
{
    if (!sautils) return;
    sautils->ScriptCommand(&scm_SET_MAX_WANTED_LEVEL, 0);
    sautils->ScriptCommand(&scm_CLEAR_WANTED_LEVEL, playerId);
}

int CleoFunctions::CREATE_CHAR(int pedType, int model, float x, float y, float z, float heading)
{
    if (!sautils) return 0;
    int handle = 0;
    sautils->ScriptCommand(&scm_CREATE_CHAR, pedType, model, x, y, z, &handle);
    if (handle)
    {
        sautils->ScriptCommand(&scm_SET_CHAR_HEADING, handle, heading);
        sautils->ScriptCommand(&scm_SET_CHAR_STAY_IN_SAME_PLACE, handle, 1);
    }
    return handle;
}

void CleoFunctions::DELETE_CHAR(int handle)
{
    if (sautils) sautils->ScriptCommand(&scm_DELETE_CHAR, handle);
}

bool CleoFunctions::CHAR_EXISTS(int handle)
{
    return sautils && sautils->ScriptCommand(&scm_DOES_CHAR_EXIST, handle);
}

void CleoFunctions::SET_CHAR_HEADING(int handle, float heading)
{
    if (sautils) sautils->ScriptCommand(&scm_SET_CHAR_HEADING, handle, heading);
}

float CleoFunctions::GROUND_Z(float x, float y, float z)
{
    float ground = z;
    if (sautils) sautils->ScriptCommand(&scm_GET_GROUND_Z, x, y, z, &ground);
    return ground;
}
