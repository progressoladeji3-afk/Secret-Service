#include "Compound.h"
#include "Interior.h"
#include "Mod.h"
#include "Menu/Menu.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Log.h"

#include <cmath>
#include <string>

// ids from data/maps/secretservice.ide
static const int GROUNDS = 18631, BUILDING = 18632, WALL = 18633;

// The old Lil' Probe'Inn lot in Las Venturas, gate facing east to the road.
// Must match data/maps/secretservice.ipl, which places the grounds and the
// building; the game loads their collision itself. The models are built at
// SCALE of the local frame used by the rest of the code.
static const float s_X = -72.0f, s_Y = 1379.0f, s_Z = 9.35f, s_Heading = 90.0f;
static const float SCALE = 0.65f;
static void** s_Models = nullptr;
static int s_Wall = 0;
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

float Compound::Floor() { return s_Z; }
float Compound::Heading() { return s_Heading; }
bool Compound::Built() { return s_Models && s_Models[GROUNDS] && s_Models[BUILDING]; }
int Compound::Revision() { return 1; }

void Compound::Door(float& x, float& y, float& z)
{
    World(0.0f, 45.2f, x, y);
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
    Menu::ShowNotification("The headquarters is fixed in Las Venturas. Go inside to set the reception.", 5000);
}

void Compound::Update(int dt)
{
    static int wait = 0;
    if (!Mod::m_HasCleoInitialized || (wait += dt) < 400 || !CleoFunctions::PLAYER_DEFINED(0)) return;
    wait = 0;

    const CVector p = CleoFunctions::GET_PLAYER_POSITION();

    // the wall behind the receptionist, only while CJ is inside
    if (Interior::Inside())
    {
        if (!s_Wall && Installed(WALL) && Loaded(WALL))
        {
            float x, y, z, h;
            Interior::ReceptionistPoint(x, y, z, h);
            const float r = h / 57.2958f;
            s_Wall = Place(WALL, x + sinf(r) * 1.6f, y - cosf(r) * 1.6f, z, h + 180.0f);
            if (s_Wall) CleoFunctions::SET_OBJECT_AREA(s_Wall, 3);
        }
        return;
    }
    Remove(s_Wall);

    // the rest is placed by the game; only warn if the files are missing
    float x, y;
    World(0.0f, 36.0f, x, y);
    if (sqrtf((p.x - x) * (p.x - x) + (p.y - y) * (p.y - y)) < 200.0f && Installed(GROUNDS)) Installed(BUILDING);
}
