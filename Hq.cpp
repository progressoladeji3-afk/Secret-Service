#include "Hq.h"
#include "Interior.h"
#include "Mod.h"
#include "Menu/Menu.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Config.h"
#include "Utils/Log.h"

#include <cmath>
#include <cstdio>
#include <string>

bool (*CalcScreenCoors)(const CVector& in, CVector* out, float* w, float* h, bool farClip, bool nearClip) = nullptr;

struct Item { const char* name; float x, y, z, heading; int handle; };

static const int CAR_MODEL = 599; // copcarru

// On the road below the steps (the steps end at about y -1742)
static Item s_Items[] = {
    { "Car 1", 1469.0f, -1736.5f, 13.4f, 90.0f, 0 },
    { "Car 2", 1481.0f, -1736.5f, 13.4f, 90.0f, 0 },
    { "Car 3", 1493.0f, -1736.5f, 13.4f, 90.0f, 0 },
};
static const int COUNT = sizeof(s_Items) / sizeof(s_Items[0]);
static int s_Next = 0;

static std::string File() { return SSConfig::GetConfigFolder() + "/hq_layout.ini"; }

static void Save()
{
    if (FILE* f = fopen(File().c_str(), "w"))
    {
        for (int i = 0; i < COUNT; ++i)
            fprintf(f, "%d %f %f %f %f\n", i, s_Items[i].x, s_Items[i].y, s_Items[i].z, s_Items[i].heading);
        fclose(f);
    }
}

void Hq::Init()
{
    if (FILE* f = fopen(File().c_str(), "r"))
    {
        int i;
        float x, y, z, h;
        while (fscanf(f, "%d %f %f %f %f", &i, &x, &y, &z, &h) == 5)
            // the old built-in spot was on the steps, so it is not kept
            if (i >= 0 && i < COUNT && fabsf(y + 1746.0f) > 0.01f)
            {
                s_Items[i].x = x; s_Items[i].y = y; s_Items[i].z = z; s_Items[i].heading = h;
            }
        fclose(f);
    }
    for (const Item& it : s_Items)
        Log::Info(std::string("HQ layout: ") + it.name + " " + std::to_string(it.x) + " " + std::to_string(it.y) + " " +
                  std::to_string(it.z) + " heading " + std::to_string(it.heading));
}

void Hq::PlaceNext()
{
    if (CleoFunctions::IS_PLAYER_IN_ANY_CAR(0))
    {
        Menu::ShowNotification("Get out of the car first.", 3000);
        return;
    }
    if (Interior::Inside())
    {
        Interior::PlaceReception();
        return;
    }
    Item& it = s_Items[s_Next];
    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    CleoFunctions::DELETE_CAR(it.handle);
    it.handle = 0;
    it.x = p.x; it.y = p.y; it.z = p.z - 1.0f;
    it.heading = CleoFunctions::GET_PLAYER_HEADING(0);
    Save();
    Log::Info(std::string("HQ layout: ") + it.name + " placed at " + std::to_string(it.x) + " " + std::to_string(it.y) +
              " " + std::to_string(it.z) + " heading " + std::to_string(it.heading));
    Menu::ShowNotification(std::string(it.name) + " placed here. Step away to see it.", 4000);
    s_Next = (s_Next + 1) % COUNT;
}

void Hq::Update(int dt)
{
    static int wait = 0;
    if (!Mod::m_HasCleoInitialized || (wait += dt) < 500 || !CleoFunctions::PLAYER_DEFINED(0)) return;
    wait = 0;

    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    for (Item& it : s_Items)
    {
        const float d = sqrtf((p.x - it.x) * (p.x - it.x) + (p.y - it.y) * (p.y - it.y));
        // released, never deleted, while CJ could be sitting in one
        if (d > 160.0f)
        {
            if (it.handle && CleoFunctions::CAR_EXISTS(it.handle)) CleoFunctions::RELEASE_CAR(it.handle);
            it.handle = 0;
            continue;
        }
        const bool exists = it.handle && CleoFunctions::CAR_EXISTS(it.handle);
        if (exists || d > 80.0f || d < 5.0f) continue; // never drop one on top of CJ

        CleoFunctions::REQUEST_MODEL(CAR_MODEL);
        if (!CleoFunctions::HAS_MODEL_LOADED(CAR_MODEL)) continue;
        it.handle = CleoFunctions::CREATE_PARKED_CAR(CAR_MODEL, it.x, it.y, it.z, it.heading);
        CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(CAR_MODEL);
    }
}
