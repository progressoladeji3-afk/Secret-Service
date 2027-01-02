#pragma once

// Thin wrappers around CLEO opcodes (via SAUtils ScriptCommand)
// Same style as Danilo's CleoFunctions (Mod Policia) — no MenuVSL.

// Guard against redefinition when MenuVSL SimpleGTA.h is also included
#ifndef __SS_CVECTOR_DEFINED__
#define __SS_CVECTOR_DEFINED__
struct CVector
{
    float x, y, z;
};
#endif

class CleoFunctions
{
public:
    static bool PLAYER_DEFINED(int playerId);
    static int  GET_PLAYER_ACTOR(int playerId);
    static void GET_CHAR_COORDINATES(int charHandle, float* x, float* y, float* z);
    static CVector GET_PLAYER_POSITION();
    static void WEAR_OUTFIT(int playerId, const char* torsoTex, const char* torsoModel,
                            const char* legsTex, const char* legsModel,
                            const char* shoeTex, const char* shoeModel);
    static void ADD_PLAYER_ARMOUR(int playerId, int amount);
    static void GIVE_PLAYER_WEAPON(int playerId, int weapon, int ammo);
    static void PLAY_SOUND(int soundId);
    static void NO_POLICE(int playerId);
    static int CREATE_CHAR(int pedType, int model, float x, float y, float z, float heading);
    static void DELETE_CHAR(int handle);
    static bool CHAR_EXISTS(int handle);
    static void SET_CHAR_HEADING(int handle, float heading);
    static float GROUND_Z(float x, float y, float z);
    static bool CHAR_ALIVE(int handle);
    static void SET_CHAR_STAY(int handle, bool stay);
    static void WALK_TO(int handle, float x, float y, float z);
    static void FACE_CHAR(int handle, int other);
    static void PLAY_ANIM(int handle, const char* anim, int ms);       // whole body
    static void PLAY_UPPER_ANIM(int handle, const char* anim, int ms); // arms only; can still move
    static int CREATE_PARKED_CAR(int model, float x, float y, float z, float heading);
    static bool CAR_EXISTS(int handle);
    static void RELEASE_CAR(int handle);
    static bool OBJECT_EXISTS(int handle);
    static float GET_PLAYER_HEADING(int playerId);
    static void DELETE_CAR(int handle);
    static int GET_WANTED_LEVEL(int playerId);
    static void MOVE_CAR(int car, float x, float y, float z, float heading);     // z = the ground under it
    static void CAR_COORDINATES(int car, float* x, float* y, float* z);
    static void BOARD_CAR(int handle, int car, int ms);                          // walk over and take the wheel
    static void WARP_INTO_CAR(int handle, int car);
    static void LEAVE_CAR(int handle, int car);
    static void DRIVE_OFF(int car);                                              // hand it to the traffic
    static bool CHAR_IN_CAR(int handle, int car);
    static void RELEASE_CHAR(int handle);
    static int CIVILIAN_NEAR(float x, float y, float z, float radius); // 0 if none
    static int BLIP_FOR_CHAR(int handle);
    static void SET_PED_DENSITY(float multiplier);
    static bool IS_PLAYER_IN_ANY_CAR(int playerId);
    static float DISTANCE_BETWEEN_POINTS(float x1, float y1, float z1, float x2, float y2, float z2);
    static void SHOW_TEXT_BOX(const char* gxt);
    static void PRINT_HELP(const char* text);

    static int  CREATE_SPHERE(float x, float y, float z, float radius);
    static void DESTROY_SPHERE(int sphere);
    static int  CREATE_MARKER_AT(float x, float y, float z, int color, int display);
    static void DISABLE_MARKER(int blip);
    static void DISABLE_ENTRY_EXIT(float x, float y, float radius);

    static bool IS_WIDGET_PRESSED(int widgetId);

    // Models
    static void REQUEST_MODEL(int modelId);
    static bool HAS_MODEL_LOADED(int modelId);
    static bool MODEL_AVAILABLE(int modelId); // alias of HAS_MODEL_LOADED (Danilo name)
    static void MARK_MODEL_AS_NO_LONGER_NEEDED(int modelId);

    // 3D world object
    static int  CREATE_OBJECT(int modelId, float x, float y, float z);
    static void DELETE_OBJECT(int objectHandle);
    static void SET_OBJECT_HEADING(int objectHandle, float heading);
    static void SET_OBJECT_COORDINATES(int objectHandle, float x, float y, float z);
    static void FREEZE_OBJECT_POSITION(int objectHandle, bool freeze);

    // Pickups — same as Mod Policia duty (model 1210, type 6)
    // Floats and spins automatically in-game
    static int  CREATE_PICKUP(int modelId, int pickupType, float x, float y, float z);
    static void DESTROY_PICKUP(int pickupHandle);

    static bool ANIMS_READY(const char* ifp);
    static void PLAY_ANIM_FROM(int handle, const char* anim, const char* ifp, int ms);
    static void PLAY_ANIM_LOOP(int handle, const char* anim, const char* ifp); // until told otherwise
    static void SEAT(int handle);                                                // fixed in place, no bumping
    static bool CHAR_MALE(int handle);
    static void SET_AREA(int area);
    static void SET_CHAR_AREA(int handle, int area);
    static void TELEPORT(int handle, float x, float y, float z, float heading);
    static int  CREATE_OBJECT_AT(int model, float x, float y, float z, float heading);
    static void SET_OBJECT_AREA(int object, int area);
    static int  CHAR_HEALTH(int handle);
    static void SET_CHAR_HEALTH(int handle, int health);
    static int  CREATE_SPRITE_BLIP(float x, float y, float z, int sprite);
    static void MOVE_CHAR(int handle, float x, float y, float z);               // z = the floor under the feet
    static void SET_OBJECT_ROTATION(int object, float rx, float ry, float rz);  // degrees
    static void SET_OBJECT_COLLISION(int object, bool on);
    static bool CHAR_PLAYING_ANIM(int handle, const char* anim);
    static void UNSEAT(int handle);                                   // free again after SEAT
    static void HOLD_OBJECT(int handle, int object, int bone);        // 5 left hand, 6 right hand
    static void HOLD_OBJECT_LEFT(int handle, int object);
    static void HIDE_MAP_OBJECT(float x, float y, float z, float radius, int model);
};
