#include "Interior.h"
#include "Compound.h"
#include "Mod.h"
#include "Menu/Menu.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Config.h"
#include "Utils/Log.h"

#include <cmath>
#include <cstdio>
#include <string>

// City Planning Department interior
static const int AREA = 3;
static const float FLOOR = 1007.4f;
static const float ARRIVE_X = 374.67f, ARRIVE_Y = 173.8f;
static const float EXIT_X = 377.4f, EXIT_Y = 173.8f;

static float s_X = 368.0f, s_Y = 173.8f, s_Heading = 270.0f; // receptionist
static bool s_DoorArmed = false, s_ExitArmed = false, s_Entered = false;
static int s_Settle = 0;
static int s_ExitSphere = 0, s_DeskSphere = 0;

static std::string File() { return SSConfig::GetConfigFolder() + "/hq_reception.ini"; }

static float Flat(float ax, float ay, float bx, float by) { return sqrtf((ax - bx) * (ax - bx) + (ay - by) * (ay - by)); }

void Interior::Init()
{
    if (FILE* f = fopen(File().c_str(), "r"))
    {
        float x, y, h;
        if (fscanf(f, "%f %f %f", &x, &y, &h) == 3) { s_X = x; s_Y = y; s_Heading = h; }
        fclose(f);
    }
}

bool Interior::Inside()
{
    if (!CleoFunctions::PLAYER_DEFINED(0)) return false;
    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    return p.z > 950.0f && Flat(p.x, p.y, ARRIVE_X, ARRIVE_Y) < 60.0f;
}

void Interior::ReceptionPoint(float& x, float& y, float& z)
{
    // a couple of steps in front of her
    const float r = s_Heading / 57.2958f;
    x = s_X - sinf(r) * 2.0f;
    y = s_Y + cosf(r) * 2.0f;
    z = FLOOR + 1.0f;
}

void Interior::ReceptionistPoint(float& x, float& y, float& z, float& heading)
{
    x = s_X; y = s_Y; z = FLOOR; heading = s_Heading;
}

static void ClearSpheres()
{
    if (s_ExitSphere) CleoFunctions::DESTROY_SPHERE(s_ExitSphere);
    if (s_DeskSphere) CleoFunctions::DESTROY_SPHERE(s_DeskSphere);
    s_ExitSphere = s_DeskSphere = 0;
}

static void MakeSpheres()
{
    float x, y, z;
    Interior::ReceptionPoint(x, y, z);
    if (!s_DeskSphere) s_DeskSphere = CleoFunctions::CREATE_SPHERE(x, y, FLOOR, 1.2f);
    if (!s_ExitSphere) s_ExitSphere = CleoFunctions::CREATE_SPHERE(EXIT_X, EXIT_Y, FLOOR, 1.0f);
}

void Interior::PlaceReception()
{
    if (!Inside()) return;
    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    s_X = p.x; s_Y = p.y; s_Heading = CleoFunctions::GET_PLAYER_HEADING(0);
    if (FILE* f = fopen(File().c_str(), "w"))
    {
        fprintf(f, "%f %f %f\n", s_X, s_Y, s_Heading);
        fclose(f);
    }
    Log::Info("Interior: reception moved to " + std::to_string(s_X) + " " + std::to_string(s_Y));
    ClearSpheres();
    Menu::ShowNotification("Reception set here. Go outside and back in.", 4000);
}

static void Leave(int actor, bool teleport)
{
    ClearSpheres();
    CleoFunctions::SET_AREA(0);
    CleoFunctions::SET_CHAR_AREA(actor, 0);
    float x, y;
    Compound::World(0.0f, 42.0f, x, y); // just outside the door, facing the gate
    if (teleport) CleoFunctions::TELEPORT(actor, x, y, Compound::Floor(), Compound::Heading() + 180.0f);
    s_Entered = false;
    s_DoorArmed = false;
}

void Interior::Update(int dt)
{
    if (!Mod::m_HasCleoInitialized || !CleoFunctions::PLAYER_DEFINED(0)) return;

    const int actor = CleoFunctions::GET_PLAYER_ACTOR(0);
    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    const bool onFoot = !CleoFunctions::IS_PLAYER_IN_ANY_CAR(0);
    if (s_Settle > 0) { s_Settle -= dt; return; }

    if (s_Entered && p.z < 950.0f)
    {
        // fell through, or was taken elsewhere (wasted, busted, mission)
        Log::Info("Interior: left unexpectedly");
        Leave(actor, Flat(p.x, p.y, ARRIVE_X, ARRIVE_Y) < 60.0f);
        return;
    }

    if (Inside())
    {
        s_Entered = true;
        MakeSpheres();
        const float d = Flat(p.x, p.y, EXIT_X, EXIT_Y);
        if (d > 1.8f) s_ExitArmed = true;
        if (s_ExitArmed && d < 1.0f && !Menu::m_Visible) { Leave(actor, true); s_Settle = 800; }
        return;
    }

    float DOOR_X, DOOR_Y, DOOR_Z;
    Compound::Door(DOOR_X, DOOR_Y, DOOR_Z);
    const float d = Flat(p.x, p.y, DOOR_X, DOOR_Y);
    if (d > 3.0f) s_DoorArmed = true;
    if (s_DoorArmed && d < 1.5f && fabsf(p.z - DOOR_Z) < 2.0f && onFoot && !Menu::m_Visible)
    {
        Log::Info("Interior: entering headquarters");
        s_DoorArmed = false;
        s_ExitArmed = false;
        s_Entered = true;
        s_Settle = 1200;
        CleoFunctions::SET_AREA(AREA);
        CleoFunctions::SET_CHAR_AREA(actor, AREA);
        CleoFunctions::TELEPORT(actor, ARRIVE_X, ARRIVE_Y, FLOOR, 90.0f);
    }
}
