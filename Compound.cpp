#include "Compound.h"
#include "Hq.h"
#include "Interior.h"
#include "Mod.h"
#include "Team.h"
#include "Menu/Menu.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Log.h"

#include <cmath>
#include <string>

// ids from data/maps/secretservice.ide
static const int GROUNDS = 18631, BUILDING = 18632, GATE = 18634, DOOR = 18650;

// The old Lil' Probe'Inn lot in Las Venturas, gate facing east to the road.
// Must match data/maps/secretservice.ipl, which places the grounds and the
// building; the game loads their collision itself. The models are built at
// SCALE of the local frame used by the rest of the code.
static const float s_X = -86.0f, s_Y = 1379.0f, s_Z = 9.35f, s_Heading = 90.0f;
static const float SCALE = 0.65f;
static void** s_Models = nullptr;
static bool s_Warned = false;

void Compound::Init()
{
    Log::Info("Compound: fixed at the Las Venturas lot");
}

void Compound::SetModelTable(void** table) { s_Models = table; }

void Compound::World(float lx, float ly, float& x, float& y)
{
    const float r = s_Heading / 57.2958f;
    lx *= SCALE;
    ly *= SCALE;
    x = s_X + cosf(r) * lx - sinf(r) * ly;
    y = s_Y + sinf(r) * lx + cosf(r) * ly;
}

void Compound::Spot(float mx, float my, float& x, float& y) { World(mx / SCALE, my / SCALE, x, y); }

void Compound::Local(float x, float y, float& mx, float& my)
{
    const float r = s_Heading / 57.2958f;
    const float dx = x - s_X, dy = y - s_Y;
    mx = cosf(r) * dx + sinf(r) * dy;
    my = -sinf(r) * dx + cosf(r) * dy;
}

float Compound::Floor() { return s_Z; }
float Compound::Heading() { return s_Heading; }
bool Compound::Built() { return s_Models && s_Models[GROUNDS] && s_Models[BUILDING]; }
int Compound::Revision() { return 1; }

void Compound::Door(float& x, float& y, float& z)
{
    World(0.0f, 45.0f, x, y);
    z = s_Z + 1.0f;
}

// Asking for a model the game does not know would crash it
static bool Installed(int id)
{
    if (s_Models && s_Models[id]) return true;
    if (!s_Warned)
    {
        s_Warned = true;
        Log::Error("Compound: model " + std::to_string(id) + " is not defined. Check secretservice.ide and gta.dat.");
        Menu::ShowNotification("HQ files are not installed yet.", 6000);
    }
    return false;
}

static bool Loaded(int id)
{
    CleoFunctions::REQUEST_MODEL(id);
    return CleoFunctions::HAS_MODEL_LOADED(id);
}

static int Place(int id, float x, float y, float z, float heading)
{
    const int object = CleoFunctions::CREATE_OBJECT_AT(id, x, y, z, heading);
    CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(id);
    Log::Info("Compound: model " + std::to_string(id) + " placed, handle " + std::to_string(object));
    return object;
}

static void Remove(int& object)
{
    if (object) CleoFunctions::DELETE_OBJECT(object);
    object = 0;
}

void Compound::MoveHere()
{
    Menu::ShowNotification("The headquarters is fixed in Las Venturas.", 5000);
}

// The sensor gate: two sliding leaves that open for CJ or any agent nearby
static const float LEAF_X = 3.1f, LEAF_Y = 1.15f, SLIDE = 6.0f; // local frame
static const float OPEN_AT = 11.0f, CLOSE_AT = 12.5f;           // metres from the gate
static const float SPEED = 1.25f;                               // full travel per second
static int s_Leaves[2] = { 0, 0 };
static float s_Open = 0.0f;                                     // 0 closed, 1 open
static bool s_WantOpen = false;

static void PlaceLeaf(int i)
{
    float x, y;
    Compound::World((i ? 1.0f : -1.0f) * (LEAF_X + SLIDE * s_Open), LEAF_Y, x, y);
    CleoFunctions::SET_OBJECT_COORDINATES(s_Leaves[i], x, y, s_Z);
}

static void UpdateGate(int dt)
{
    static int sense = 0;
    static bool near = false;
    if ((sense += dt) >= 150)
    {
        sense = 0;
        float x, y;
        Compound::World(0.0f, 0.0f, x, y);
        const CVector p = CleoFunctions::GET_PLAYER_POSITION();
        const float d = sqrtf((p.x - x) * (p.x - x) + (p.y - y) * (p.y - y));
        near = !Interior::Inside() && Compound::Built() && d < 150.0f;
        const float range = s_WantOpen ? CLOSE_AT : OPEN_AT;
        s_WantOpen = near && (d < range || Team::AgentNear(x, y, range) || Hq::CarNear(x, y, range));
    }

    if (!near)
    {
        Remove(s_Leaves[0]);
        Remove(s_Leaves[1]);
        s_Open = 0.0f;
        return;
    }

    const float before = s_Open;
    s_Open += (s_WantOpen ? 1.0f : -1.0f) * SPEED * (dt > 100 ? 100 : dt) / 1000.0f;
    s_Open = s_Open < 0.0f ? 0.0f : s_Open > 1.0f ? 1.0f : s_Open;

    for (int i = 0; i < 2; ++i)
    {
        if (s_Leaves[i] && !CleoFunctions::OBJECT_EXISTS(s_Leaves[i])) s_Leaves[i] = 0;
        if (!s_Leaves[i])
        {
            if (!Installed(GATE) || !Loaded(GATE)) return;
            float x, y;
            Compound::World((i ? 1.0f : -1.0f) * (LEAF_X + SLIDE * s_Open), LEAF_Y, x, y);
            s_Leaves[i] = Place(GATE, x, y, s_Z, s_Heading);
        }
        else if (s_Open != before) PlaceLeaf(i);
    }
}

// The glass entrance doors: they part for CJ or any agent, from either side
static const float GLASS_X = 1.6f, GLASS_Y = 46.0f, GLASS_SLIDE = 3.2f; // local frame
struct Doors { int leaf[2]; float open; bool want; };
static Doors s_Front = { { 0, 0 }, 0.0f, false };

bool Compound::DoorOpen() { return s_Front.open > 0.7f; }

static void Slide(Doors& d, int dt, bool present)
{
    if (!present)
    {
        Remove(d.leaf[0]);
        Remove(d.leaf[1]);
        d.open = 0.0f;
        return;
    }

    float sx, sy;
    Compound::World(0.0f, GLASS_Y, sx, sy);
    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    const float range = d.want ? 5.0f : 4.2f;
    d.want = sqrtf((p.x - sx) * (p.x - sx) + (p.y - sy) * (p.y - sy)) < range || Team::AgentNear(sx, sy, range);

    d.open += (d.want ? 1.0f : -1.0f) * 1.6f * (dt > 100 ? 100 : dt) / 1000.0f;
    d.open = d.open < 0.0f ? 0.0f : d.open > 1.0f ? 1.0f : d.open;

    for (int i = 0; i < 2; ++i)
    {
        float x, y;
        Compound::World((i ? 1.0f : -1.0f) * (GLASS_X + GLASS_SLIDE * d.open), GLASS_Y, x, y);

        if (d.leaf[i] && !CleoFunctions::OBJECT_EXISTS(d.leaf[i])) d.leaf[i] = 0;
        if (!d.leaf[i])
        {
            if (!Installed(DOOR) || !Loaded(DOOR)) return;
            d.leaf[i] = Place(DOOR, x, y, s_Z, s_Heading);
        }
        else CleoFunctions::SET_OBJECT_COORDINATES(d.leaf[i], x, y, s_Z);
    }
}

// The sliding doors of the upstairs rooms: one leaf each, in the walls between them
static const float DOOR_AT[] = { -16.0f, -11.0f, -6.0f, 6.0f, 13.5f }; // metres across
static const float DOOR_R[] = { 4.0f, 12.0f, 12.0f, 12.0f, 4.0f };     // and back from the glass
static const float DOOR_TRAVEL = 2.0f;
static const int ROOM_DOORS = 5;
static int s_RoomLeaf[ROOM_DOORS] = {};
static float s_RoomOpen[ROOM_DOORS] = {};

static void UpdateRoomDoors(int dt, bool present, const CVector& p)
{
    const float level = s_Z + Interior::UPSTAIRS;
    for (int i = 0; i < ROOM_DOORS; ++i)
    {
        if (!present)
        {
            Remove(s_RoomLeaf[i]);
            s_RoomOpen[i] = 0.0f;
            continue;
        }
        float x, y;
        Compound::Spot(DOOR_AT[i], 30.0f + DOOR_R[i], x, y);
        const bool cj = (p.x - x) * (p.x - x) + (p.y - y) * (p.y - y) < 2.6f * 2.6f && fabsf(p.z - 1.0f - level) < 1.5f;
        static bool told = false;
        if (i == 0) // the Director's door stays shut to CJ
        {
            if (cj && !told) Menu::ShowNotification("DIRECTOR'S OFFICE: the Director has a visitor. Wait to be called.", 5000);
            told = cj;
        }
        const bool want = (cj && i != 0) || Team::AgentNear(x, y, 2.4f, level);
        const float before = s_RoomOpen[i];
        float open = before + (want ? 1.0f : -1.0f) * 2.0f * (dt > 100 ? 100 : dt) / 1000.0f;
        open = open < 0.0f ? 0.0f : open > 1.0f ? 1.0f : open;
        s_RoomOpen[i] = open;

        // just off the wall, so the two do not flicker through each other
        Compound::Spot(DOOR_AT[i] + 0.22f, 30.0f + DOOR_R[i] - DOOR_TRAVEL * open, x, y);
        if (s_RoomLeaf[i] && !CleoFunctions::OBJECT_EXISTS(s_RoomLeaf[i])) s_RoomLeaf[i] = 0;
        if (!s_RoomLeaf[i])
        {
            if (!Installed(DOOR) || !Loaded(DOOR)) continue;
            s_RoomLeaf[i] = Place(DOOR, x, y, level, s_Heading + 90.0f);
        }
        else if (open != before)
            CleoFunctions::SET_OBJECT_COORDINATES(s_RoomLeaf[i], x, y, level);
    }
}

void Compound::Update(int dt)
{
    if (!Mod::m_HasCleoInitialized || !CleoFunctions::PLAYER_DEFINED(0)) return;
    UpdateGate(dt);

    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    float x, y;
    World(0.0f, GLASS_Y, x, y);
    Slide(s_Front, dt, Built() && sqrtf((p.x - x) * (p.x - x) + (p.y - y) * (p.y - y)) < 120.0f);

    float cx, cy;
    Spot(0.0f, 37.0f, cx, cy);
    UpdateRoomDoors(dt, Built() && sqrtf((p.x - cx) * (p.x - cx) + (p.y - cy) * (p.y - cy)) < 45.0f, p);

    // the rest is placed by the game; only warn if the files are missing
    static int wait = 0;
    if ((wait += dt) < 400) return;
    wait = 0;
    World(0.0f, 36.0f, x, y);
    if (sqrtf((p.x - x) * (p.x - x) + (p.y - y) * (p.y - y)) < 200.0f && Installed(GROUNDS)) Installed(BUILDING);
}
