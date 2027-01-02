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
static DEFOPCODE(02A8, ADD_SPRITE_BLIP, fffiv);
static DEFOPCODE(0226, GET_CHAR_HEALTH, iv);
static DEFOPCODE(0223, SET_CHAR_HEALTH, ii);
static DEFOPCODE(09B4, SET_CLOSEST_ENTRY_EXIT_FLAG, fffii);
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

static DEFOPCODE(0118, IS_CHAR_DEAD, i);
static DEFOPCODE(05D3, TASK_GO_STRAIGHT_TO_COORD, ifffii);
static DEFOPCODE(0639, TASK_TURN_CHAR_TO_FACE_CHAR, ii);
static DEFOPCODE(0605, TASK_PLAY_ANIM, issfiiiii);
static DEFOPCODE(0A1A, TASK_PLAY_ANIM_SECONDARY, issfiiiii);
static DEFOPCODE(00A5, CREATE_CAR, ifffv);
static DEFOPCODE(04D7, FREEZE_CHAR_POSITION, ii);
static DEFOPCODE(0619, SET_CHAR_COLLISION, ii);
static DEFOPCODE(0175, SET_CAR_HEADING, if);
static DEFOPCODE(0229, CHANGE_CAR_COLOUR, iii);
static DEFOPCODE(056E, DOES_VEHICLE_EXIST, i);
static DEFOPCODE(01C3, MARK_CAR_AS_NO_LONGER_NEEDED, i);
static DEFOPCODE(03CA, DOES_OBJECT_EXIST, i);
static DEFOPCODE(0172, GET_CHAR_HEADING, iv);

static DEFOPCODE(00A6, DELETE_CAR, i);
static DEFOPCODE(01C2, MARK_CHAR_AS_NO_LONGER_NEEDED, i);
static DEFOPCODE(073F, GET_RANDOM_CHAR_IN_SPHERE, ffffiiiv);
static DEFOPCODE(0187, ADD_BLIP_FOR_CHAR, iv);
static DEFOPCODE(03DE, SET_PED_DENSITY_MULTIPLIER, f);
static DEFOPCODE(04ED, REQUEST_ANIMATION, s);
static DEFOPCODE(04EE, HAS_ANIMATION_LOADED, s);
static DEFOPCODE(03A3, IS_CHAR_MALE, i);
static DEFOPCODE(04BB, SET_AREA_VISIBLE, i);
static DEFOPCODE(0860, SET_CHAR_AREA_VISIBLE, ii);
static DEFOPCODE(00A1, SET_CHAR_COORDINATES, ifff);
static DEFOPCODE(04E4, REQUEST_COLLISION, ff);
static DEFOPCODE(03CB, LOAD_SCENE, fff);

// Models / objects
static DEFOPCODE(0247, REQUEST_MODEL, i);
static DEFOPCODE(0248, HAS_MODEL_LOADED, i);
static DEFOPCODE(0249, MARK_MODEL_AS_NO_LONGER_NEEDED, i);
static DEFOPCODE(0107, CREATE_OBJECT, ifffv);
static DEFOPCODE(029B, CREATE_OBJECT_NO_OFFSET, ifffv);
static DEFOPCODE(0566, SET_OBJECT_AREA_VISIBLE, ii);
static DEFOPCODE(0108, DELETE_OBJECT, i);
static DEFOPCODE(0177, SET_OBJECT_HEADING, if);
static DEFOPCODE(01BC, SET_OBJECT_COORDINATES, ifff);
static DEFOPCODE(0363, SET_VISIBILITY_OF_CLOSEST_OBJECT_OF_TYPE, ffffii);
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

int CleoFunctions::CREATE_SPRITE_BLIP(float x, float y, float z, int sprite)
{
    if (!sautils) return 0;
    int blip = 0;
    sautils->ScriptCommand(&scm_ADD_SPRITE_BLIP, x, y, z, sprite, &blip);
    return blip;
}

int CleoFunctions::CHAR_HEALTH(int handle)
{
    int health = 100;
    if (CHAR_ALIVE(handle)) sautils->ScriptCommand(&scm_GET_CHAR_HEALTH, handle, &health);
    return health;
}

void CleoFunctions::SET_CHAR_HEALTH(int handle, int health)
{
    if (CHAR_ALIVE(handle)) sautils->ScriptCommand(&scm_SET_CHAR_HEALTH, handle, health);
}

// 16384 is the game's "doorway usable" flag
void CleoFunctions::DISABLE_ENTRY_EXIT(float x, float y, float radius)
{
    if (!sautils) return;
    sautils->ScriptCommand(&scm_SET_CLOSEST_ENTRY_EXIT_FLAG, x, y, radius, 16384, 0);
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

bool CleoFunctions::CHAR_ALIVE(int handle)
{
    return CHAR_EXISTS(handle) && !sautils->ScriptCommand(&scm_IS_CHAR_DEAD, handle);
}

void CleoFunctions::SET_CHAR_STAY(int handle, bool stay)
{
    if (CHAR_ALIVE(handle)) sautils->ScriptCommand(&scm_SET_CHAR_STAY_IN_SAME_PLACE, handle, stay ? 1 : 0);
}

void CleoFunctions::WALK_TO(int handle, float x, float y, float z)
{
    // 4 = walking pace; give up after 7 seconds if something is in the way
    if (CHAR_ALIVE(handle)) sautils->ScriptCommand(&scm_TASK_GO_STRAIGHT_TO_COORD, handle, x, y, z, 4, 7000);
}

void CleoFunctions::FACE_CHAR(int handle, int other)
{
    if (CHAR_ALIVE(handle) && CHAR_ALIVE(other))
        sautils->ScriptCommand(&scm_TASK_TURN_CHAR_TO_FACE_CHAR, handle, other);
}

// These animations are in ped.ifp, which the game always has loaded
void CleoFunctions::PLAY_ANIM(int handle, const char* anim, int ms)
{
    if (CHAR_ALIVE(handle))
        sautils->ScriptCommand(&scm_TASK_PLAY_ANIM, handle, anim, "PED", 4.0f, 1, 0, 0, 0, ms);
}

void CleoFunctions::PLAY_UPPER_ANIM(int handle, const char* anim, int ms)
{
    if (CHAR_ALIVE(handle))
        sautils->ScriptCommand(&scm_TASK_PLAY_ANIM_SECONDARY, handle, anim, "PED", 4.0f, 1, 0, 0, 0, ms);
}

static DEFOPCODE(00AA, GET_CAR_COORDINATES, ivvv);
static DEFOPCODE(00AB, SET_CAR_COORDINATES, ifff);
static DEFOPCODE(05CB, TASK_ENTER_CAR_AS_DRIVER, iii);
static DEFOPCODE(05CD, TASK_LEAVE_CAR, ii);
static DEFOPCODE(036A, WARP_CHAR_INTO_CAR, ii);
static DEFOPCODE(00A8, CAR_WANDER_RANDOMLY, i);
static DEFOPCODE(00AD, SET_CAR_CRUISE_SPEED, if);
static DEFOPCODE(00DB, IS_CHAR_IN_CAR, ii);

void CleoFunctions::MOVE_CAR(int car, float x, float y, float z, float heading)
{
    if (!CAR_EXISTS(car)) return;
    sautils->ScriptCommand(&scm_SET_CAR_COORDINATES, car, x, y, z);
    sautils->ScriptCommand(&scm_SET_CAR_HEADING, car, heading);
}

void CleoFunctions::CAR_COORDINATES(int car, float* x, float* y, float* z)
{
    if (CAR_EXISTS(car)) sautils->ScriptCommand(&scm_GET_CAR_COORDINATES, car, x, y, z);
}

void CleoFunctions::BOARD_CAR(int handle, int car, int ms)
{
    if (CHAR_ALIVE(handle) && CAR_EXISTS(car)) sautils->ScriptCommand(&scm_TASK_ENTER_CAR_AS_DRIVER, handle, car, ms);
}

void CleoFunctions::WARP_INTO_CAR(int handle, int car)
{
    if (CHAR_ALIVE(handle) && CAR_EXISTS(car)) sautils->ScriptCommand(&scm_WARP_CHAR_INTO_CAR, handle, car);
}

void CleoFunctions::LEAVE_CAR(int handle, int car)
{
    if (CHAR_ALIVE(handle) && CAR_EXISTS(car)) sautils->ScriptCommand(&scm_TASK_LEAVE_CAR, handle, car);
}

void CleoFunctions::DRIVE_OFF(int car)
{
    if (!CAR_EXISTS(car)) return;
    sautils->ScriptCommand(&scm_SET_CAR_CRUISE_SPEED, car, 12.0f);
    sautils->ScriptCommand(&scm_CAR_WANDER_RANDOMLY, car);
}

bool CleoFunctions::CHAR_IN_CAR(int handle, int car)
{
    return CHAR_ALIVE(handle) && CAR_EXISTS(car) && sautils->ScriptCommand(&scm_IS_CHAR_IN_CAR, handle, car);
}

static DEFOPCODE(01C0, GET_WANTED_LEVEL, iv);

int CleoFunctions::GET_WANTED_LEVEL(int playerId)
{
    int level = 0;
    if (sautils) sautils->ScriptCommand(&scm_GET_WANTED_LEVEL, playerId, &level);
    return level;
}

int CleoFunctions::CREATE_PARKED_CAR(int model, float x, float y, float z, float heading)
{
    if (!sautils) return 0;
    int car = 0;
    sautils->ScriptCommand(&scm_CREATE_CAR, model, x, y, z, &car);
    if (car)
    {
        sautils->ScriptCommand(&scm_SET_CAR_HEADING, car, heading);
        sautils->ScriptCommand(&scm_CHANGE_CAR_COLOUR, car, 0, 0); // black
    }
    return car;
}

bool CleoFunctions::CAR_EXISTS(int handle)
{
    return sautils && sautils->ScriptCommand(&scm_DOES_VEHICLE_EXIST, handle);
}

void CleoFunctions::RELEASE_CAR(int handle)
{
    if (sautils) sautils->ScriptCommand(&scm_MARK_CAR_AS_NO_LONGER_NEEDED, handle);
}

bool CleoFunctions::OBJECT_EXISTS(int handle)
{
    return sautils && sautils->ScriptCommand(&scm_DOES_OBJECT_EXIST, handle);
}

float CleoFunctions::GET_PLAYER_HEADING(int playerId)
{
    float heading = 0.0f;
    int actor = GET_PLAYER_ACTOR(playerId);
    if (sautils && actor > 0) sautils->ScriptCommand(&scm_GET_CHAR_HEADING, actor, &heading);
    return heading;
}

void CleoFunctions::DELETE_CAR(int handle)
{
    if (CAR_EXISTS(handle)) sautils->ScriptCommand(&scm_DELETE_CAR, handle);
}

void CleoFunctions::RELEASE_CHAR(int handle)
{
    if (CHAR_EXISTS(handle)) sautils->ScriptCommand(&scm_MARK_CHAR_AS_NO_LONGER_NEEDED, handle);
}

int CleoFunctions::CIVILIAN_NEAR(float x, float y, float z, float radius)
{
    if (!sautils) return 0;
    int ped = -1;
    if (!sautils->ScriptCommand(&scm_GET_RANDOM_CHAR_IN_SPHERE, x, y, z, radius, 1, 0, 0, &ped)) return 0;
    return ped > 0 ? ped : 0;
}

int CleoFunctions::BLIP_FOR_CHAR(int handle)
{
    int blip = 0;
    if (CHAR_EXISTS(handle)) sautils->ScriptCommand(&scm_ADD_BLIP_FOR_CHAR, handle, &blip);
    return blip;
}

void CleoFunctions::SET_PED_DENSITY(float multiplier)
{
    if (sautils) sautils->ScriptCommand(&scm_SET_PED_DENSITY_MULTIPLIER, multiplier);
}

// Talk and gesture animations outside ped.ifp have to be loaded first
bool CleoFunctions::ANIMS_READY(const char* ifp)
{
    if (!sautils) return false;
    if (sautils->ScriptCommand(&scm_HAS_ANIMATION_LOADED, ifp)) return true;
    sautils->ScriptCommand(&scm_REQUEST_ANIMATION, ifp);
    return false;
}

void CleoFunctions::PLAY_ANIM_FROM(int handle, const char* anim, const char* ifp, int ms)
{
    if (!CHAR_ALIVE(handle)) return;
    if (!ANIMS_READY(ifp)) { PLAY_ANIM(handle, "IDLE_chat", ms); return; }
    sautils->ScriptCommand(&scm_TASK_PLAY_ANIM, handle, anim, ifp, 4.0f, 1, 0, 0, 0, ms);
}

void CleoFunctions::PLAY_ANIM_LOOP(int handle, const char* anim, const char* ifp)
{
    if (CHAR_ALIVE(handle) && ANIMS_READY(ifp))
        sautils->ScriptCommand(&scm_TASK_PLAY_ANIM, handle, anim, ifp, 4.0f, 1, 0, 0, 0, -1);
}

void CleoFunctions::SEAT(int handle)
{
    if (!CHAR_ALIVE(handle)) return;
    sautils->ScriptCommand(&scm_SET_CHAR_COLLISION, handle, 0);
    sautils->ScriptCommand(&scm_FREEZE_CHAR_POSITION, handle, 1);
}

bool CleoFunctions::CHAR_MALE(int handle)
{
    return CHAR_EXISTS(handle) && sautils->ScriptCommand(&scm_IS_CHAR_MALE, handle);
}

void CleoFunctions::SET_AREA(int area)
{
    if (!sautils) return;
    sautils->ScriptCommand(&scm_SET_AREA_VISIBLE, area);
}

void CleoFunctions::SET_CHAR_AREA(int handle, int area)
{
    if (CHAR_EXISTS(handle)) sautils->ScriptCommand(&scm_SET_CHAR_AREA_VISIBLE, handle, area);
}

// Loads the surroundings first so nobody falls through the floor
static DEFOPCODE(0453, SET_OBJECT_ROTATION, ifff);
static DEFOPCODE(0382, SET_OBJECT_COLLISION, ii);
static DEFOPCODE(0611, IS_CHAR_PLAYING_ANIM, is);

void CleoFunctions::MOVE_CHAR(int handle, float x, float y, float z)
{
    if (CHAR_ALIVE(handle)) sautils->ScriptCommand(&scm_SET_CHAR_COORDINATES, handle, x, y, z);
}

void CleoFunctions::SET_OBJECT_ROTATION(int object, float rx, float ry, float rz)
{
    if (sautils && object) sautils->ScriptCommand(&scm_SET_OBJECT_ROTATION, object, rx, ry, rz);
}

void CleoFunctions::SET_OBJECT_COLLISION(int object, bool on)
{
    if (sautils && object) sautils->ScriptCommand(&scm_SET_OBJECT_COLLISION, object, on ? 1 : 0);
}

bool CleoFunctions::CHAR_PLAYING_ANIM(int handle, const char* anim)
{
    return CHAR_ALIVE(handle) && sautils->ScriptCommand(&scm_IS_CHAR_PLAYING_ANIM, handle, anim);
}

static DEFOPCODE(070A, TASK_PICK_UP_OBJECT, iifffiissi);
static DEFOPCODE(09A0, TASK_PICK_UP_SECOND_OBJECT, iifffiissi);

void CleoFunctions::UNSEAT(int handle)
{
    if (!CHAR_ALIVE(handle)) return;
    sautils->ScriptCommand(&scm_FREEZE_CHAR_POSITION, handle, 0);
    sautils->ScriptCommand(&scm_SET_CHAR_COLLISION, handle, 1);
}

void CleoFunctions::HOLD_OBJECT(int handle, int object, int bone)
{
    if (CHAR_ALIVE(handle) && object)
        sautils->ScriptCommand(&scm_TASK_PICK_UP_OBJECT, handle, object, 0.0f, 0.0f, 0.0f, bone, 16, "NULL", "NULL", -1);
}

void CleoFunctions::HOLD_OBJECT_LEFT(int handle, int object)
{
    if (CHAR_ALIVE(handle) && object)
        sautils->ScriptCommand(&scm_TASK_PICK_UP_SECOND_OBJECT, handle, object, 0.0f, 0.0f, 0.0f, 5, 16, "NULL", "NULL", -1);
}

void CleoFunctions::TELEPORT(int handle, float x, float y, float z, float heading)
{
    if (!CHAR_EXISTS(handle)) return;
    sautils->ScriptCommand(&scm_REQUEST_COLLISION, x, y);
    sautils->ScriptCommand(&scm_LOAD_SCENE, x, y, z);
    sautils->ScriptCommand(&scm_SET_CHAR_COORDINATES, handle, x, y, z);
    sautils->ScriptCommand(&scm_SET_CHAR_HEADING, handle, heading);
}

int CleoFunctions::CREATE_OBJECT_AT(int model, float x, float y, float z, float heading)
{
    if (!sautils) return 0;
    int object = 0;
    sautils->ScriptCommand(&scm_CREATE_OBJECT_NO_OFFSET, model, x, y, z, &object);
    if (object) sautils->ScriptCommand(&scm_SET_OBJECT_HEADING, object, heading);
    return object;
}

void CleoFunctions::HIDE_MAP_OBJECT(float x, float y, float z, float radius, int model)
{
    if (sautils) sautils->ScriptCommand(&scm_SET_VISIBILITY_OF_CLOSEST_OBJECT_OF_TYPE, x, y, z, radius, model, 0);
}

void CleoFunctions::SET_OBJECT_AREA(int object, int area)
{
    if (OBJECT_EXISTS(object)) sautils->ScriptCommand(&scm_SET_OBJECT_AREA_VISIBLE, object, area);
}
