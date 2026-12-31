#include "Interior.h"
#include "Compound.h"
#include "Mod.h"
#include "Menu/Menu.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Log.h"

#include <cmath>

static const int ROOM_FIRST = 18640, ROOM_LAST = 18649, BADGE = 18651;
static const float ARRIVE_Y = 4.5f;                       // local, just inside the doors
static const float DESK_Y = 11.2f, RECEPTIONIST_Y = 15.6f;

static bool s_DoorArmed = false, s_ExitArmed = false, s_Entered = false;
static int s_Settle = 0;
static int s_DeskSphere = 0, s_Badge = 0;
static float s_Turn = 0.0f;

static float Flat(float ax, float ay, float bx, float by) { return sqrtf((ax - bx) * (ax - bx) + (ay - by) * (ay - by)); }

void Interior::Init() {}

bool Interior::Inside()
{
    if (!CleoFunctions::PLAYER_DEFINED(0)) return false;
    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    return p.z > Z - 50.0f && Flat(p.x, p.y, X, Y + 20.0f) < 70.0f;
}

void Interior::ReceptionPoint(float& x, float& y, float& z)
{
    x = X; y = Y + DESK_Y; z = Z + 1.0f;
}

void Interior::ReceptionistPoint(float& x, float& y, float& z, float& heading)
{
    x = X; y = Y + RECEPTIONIST_Y; z = Z; heading = 180.0f;
}

// Things CJ can use by walking up to them
enum Use { MEAL, ARMOUR, PUNCH, DESK_MENU, RADIO, NOTE };
struct Spot { float x, y, z; Use use; const char* text; bool inside; };
static Spot s_Spots[] = {
    {  27.8f, 16.2f, 0.0f, MEAL,      "Canteen: meal served, health restored.", false },
    {  14.0f, 10.0f, 5.2f, ARMOUR,    "Training: body armour collected.", false },
    {  13.0f, 17.2f, 5.2f, PUNCH,     "Training: working the bag.", false },
    {  22.6f,  7.0f, 5.2f, PUNCH,     "Training: working the bag.", false },
    { -18.0f,  4.7f, 5.2f, DESK_MENU, "Operations console.", false },
    {   0.0f, 36.0f, 5.2f, DESK_MENU, "Briefing podium.", false },
    {  32.0f,  5.1f, 5.2f, RADIO,     "Communications: radio check. All posts reading loud and clear.", false },
    {  18.0f,  8.7f, 0.0f, NOTE,      "Data Center: systems secure. No intrusions found.", false },
    { -32.0f,  7.9f, 0.0f, NOTE,      "Evidence Room: chain of custody logged.", false },
    { -18.0f,  5.3f, 0.0f, NOTE,      "Administrative Offices: your file is up to date.", false },
    { -32.0f, 10.0f, 5.2f, NOTE,      "Director's Office: the Director expects your best, Agent.", false },
};

static void UseSpot(const Spot& s, int actor)
{
    if (!Mod::m_IsAgent)
    {
        Menu::ShowNotification("Agents only. Apply at reception first.", 3000);
        return;
    }
    Menu::ShowNotification(s.text, 4000);
    switch (s.use)
    {
        case MEAL:
            if (CleoFunctions::CHAR_HEALTH(actor) < 100) CleoFunctions::SET_CHAR_HEALTH(actor, 100);
            break;
        case ARMOUR: CleoFunctions::ADD_PLAYER_ARMOUR(0, 100); break;
        case PUNCH: CleoFunctions::PLAY_ANIM_FROM(actor, "gym_shadowbox", "GYMNASIUM", 4000); break;
        case RADIO: CleoFunctions::PLAY_SOUND(1052); break;
        case DESK_MENU: Menu::OpenMain(); break;
        case NOTE: break;
    }
}

static void Clear()
{
    if (s_DeskSphere) CleoFunctions::DESTROY_SPHERE(s_DeskSphere);
    if (s_Badge) CleoFunctions::DELETE_OBJECT(s_Badge);
    s_DeskSphere = s_Badge = 0;
}

// the reception marker: a ring on the floor with our badge turning above it
static void Marker(int dt)
{
    if (!s_DeskSphere)
        s_DeskSphere = CleoFunctions::CREATE_SPHERE(Interior::X, Interior::Y + DESK_Y, Interior::Z, 1.2f);
    if (s_Badge && !CleoFunctions::OBJECT_EXISTS(s_Badge)) s_Badge = 0;
    if (!s_Badge)
    {
        CleoFunctions::REQUEST_MODEL(BADGE);
        if (!CleoFunctions::HAS_MODEL_LOADED(BADGE)) return;
        s_Badge = CleoFunctions::CREATE_OBJECT_AT(BADGE, Interior::X, Interior::Y + DESK_Y, Interior::Z + 2.2f, 0.0f);
        if (s_Badge) CleoFunctions::SET_OBJECT_AREA(s_Badge, Interior::AREA);
        CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(BADGE);
        return;
    }
    s_Turn = fmodf(s_Turn + 0.09f * (dt > 100 ? 100 : dt), 360.0f);
    CleoFunctions::SET_OBJECT_HEADING(s_Badge, s_Turn);
}

static void Leave(int actor, bool teleport)
{
    Clear();
    CleoFunctions::SET_AREA(0);
    CleoFunctions::SET_CHAR_AREA(actor, 0);
    float x, y;
    Compound::World(0.0f, 40.0f, x, y); // outside the doors, facing the gate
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

    if (s_Entered && p.z < Z - 50.0f)
    {
        // fell through, or was taken elsewhere (wasted, busted, mission)
        Log::Info("Interior: left unexpectedly");
        Leave(actor, Flat(p.x, p.y, X, Y + 20.0f) < 70.0f);
        return;
    }

    if (Inside())
    {
        s_Entered = true;
        Marker(dt);
        CleoFunctions::ANIMS_READY("GYMNASIUM");

        const float lx = p.x - X, ly = p.y - Y, lz = p.z - Z;
        for (Spot& s : s_Spots)
        {
            const bool near = Flat(lx, ly, s.x, s.y) < 1.2f && fabsf(lz - 1.0f - s.z) < 1.5f;
            if (near && !s.inside && !Menu::m_Visible) UseSpot(s, actor);
            s.inside = near;
        }

        if (ly > 2.5f) s_ExitArmed = true;
        if (s_ExitArmed && ly < 1.1f && fabsf(lx) < 2.0f && lz < 3.0f && !Menu::m_Visible)
        {
            Leave(actor, true);
            s_Settle = 800;
        }
        return;
    }

    float doorX, doorY, doorZ;
    Compound::Door(doorX, doorY, doorZ);
    const float d = Flat(p.x, p.y, doorX, doorY);
    if (d > 3.0f) s_DoorArmed = true;
    if (s_DoorArmed && d < 1.6f && fabsf(p.z - doorZ) < 2.0f && onFoot && Compound::DoorOpen() && !Menu::m_Visible)
    {
        Log::Info("Interior: entering headquarters");
        s_DoorArmed = false;
        s_ExitArmed = false;
        s_Entered = true;
        s_Settle = 1200;
        for (int id = ROOM_FIRST; id <= ROOM_LAST; ++id) CleoFunctions::REQUEST_MODEL(id);
        CleoFunctions::SET_AREA(AREA);
        CleoFunctions::SET_CHAR_AREA(actor, AREA);
        CleoFunctions::TELEPORT(actor, X, Y + ARRIVE_Y, Z, 0.0f);
        for (int id = ROOM_FIRST; id <= ROOM_LAST; ++id) CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(id);
    }
}
