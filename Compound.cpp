#include "Compound.h"
#include "Interior.h"
#include "Mod.h"
#include "SecretServiceHQ.h"
#include "Menu/Menu.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Config.h"
#include "Utils/Log.h"

#include <cmath>
#include <cstdio>
#include <string>

// ids from data/maps/secretservice.ide
static const int GROUNDS = 18631, BUILDING = 18632, WALL = 18633;

// Santa Maria beach. An estimate: "Move HQ here" puts it exactly where wanted.
static float s_X = 350.0f, s_Y = -1800.0f, s_Z = 4.0f, s_Heading = 180.0f;
static void** s_Models = nullptr;
static int s_Ground = 0, s_Building = 0, s_Wall = 0;
static int s_Revision = 1;
static bool s_Warned = false;

static std::string File() { return SSConfig::GetConfigFolder() + "/hq_site.ini"; }

void Compound::Init()
{
    if (FILE* f = fopen(File().c_str(), "r"))
    {
        float x, y, z, h;
        if (fscanf(f, "%f %f %f %f", &x, &y, &z, &h) == 4) { s_X = x; s_Y = y; s_Z = z; s_Heading = h; }
        fclose(f);
    }
    Log::Info("Compound: gate at " + std::to_string(s_X) + " " + std::to_string(s_Y) + " " + std::to_string(s_Z) +
              " heading " + std::to_string(s_Heading));
}

void Compound::SetModelTable(void** table) { s_Models = table; }

void Compound::World(float lx, float ly, float& x, float& y)
{
    const float r = s_Heading / 57.2958f;
    x = s_X + cosf(r) * lx - sinf(r) * ly;
    y = s_Y + sinf(r) * lx + cosf(r) * ly;
}

float Compound::Floor() { return s_Z; }
float Compound::Heading() { return s_Heading; }
bool Compound::Built() { return s_Ground != 0; }
int Compound::Revision() { return s_Revision; }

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
    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    s_Heading = CleoFunctions::GET_PLAYER_HEADING(0);
    const float r = s_Heading / 57.2958f;
    // the gate goes ahead of CJ so that nothing lands on top of him
    s_X = p.x - sinf(r) * 12.0f;
    s_Y = p.y + cosf(r) * 12.0f;
    s_Z = p.z - 0.5f; // half a metre above his feet
    if (FILE* f = fopen(File().c_str(), "w"))
    {
        fprintf(f, "%f %f %f %f\n", s_X, s_Y, s_Z, s_Heading);
        fclose(f);
    }
    Remove(s_Ground);
    Remove(s_Building);
    ++s_Revision;
    SecretServiceHQ::MoveMarker();
    Log::Info("Compound: moved to " + std::to_string(s_X) + " " + std::to_string(s_Y) + " " + std::to_string(s_Z) +
              " heading " + std::to_string(s_Heading));
    Menu::ShowNotification("Headquarters moved in front of you.", 4000);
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

    float cx, cy;
    World(0.0f, 36.0f, cx, cy);
    const float d = sqrtf((p.x - cx) * (p.x - cx) + (p.y - cy) * (p.y - cy));
    if (d > 340.0f)
    {
        Remove(s_Ground);
        Remove(s_Building);
        return;
    }
    if (d > 290.0f || !Installed(GROUNDS) || !Installed(BUILDING)) return;
    if (!s_Ground && Loaded(GROUNDS)) s_Ground = Place(GROUNDS, s_X, s_Y, s_Z, s_Heading);
    if (!s_Building && Loaded(BUILDING)) s_Building = Place(BUILDING, s_X, s_Y, s_Z, s_Heading);
}
