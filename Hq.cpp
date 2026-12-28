#include "Hq.h"
#include "Compound.h"
#include "Interior.h"
#include "Mod.h"
#include "Menu/Menu.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Log.h"

#include <cmath>

bool (*CalcScreenCoors)(const CVector& in, CVector* out, float* w, float* h, bool farClip, bool nearClip) = nullptr;

// spot in the compound (see Compound.h), heading relative to it, vehicle model
struct Item { float x, y, heading; int model; int handle; };

static Item s_Items[] = {
    { -24.0f, 12.0f, -90.0f, 599, 0 }, // service SUVs
    { -24.0f, 17.0f, -90.0f, 599, 0 },
    { -24.0f, 22.0f, -90.0f, 599, 0 },
    { -37.0f, 12.0f, -90.0f, 490, 0 }, // field agent SUV
    { -37.0f, 17.0f, -90.0f, 490, 0 },
    { -37.0f, 32.0f, -90.0f, 427, 0 }, // armoured response
    {  24.0f, 12.0f,  90.0f, 426, 0 }, // unmarked sedans
    {  24.0f, 17.0f,  90.0f, 426, 0 },
    {  24.0f, 27.0f,  90.0f, 409, 0 }, // limousine
    {  37.0f, 12.0f,  90.0f, 482, 0 }, // support van
    {  37.0f, 22.0f,  90.0f, 528, 0 }, // tactical truck
    {  24.0f, 37.0f,  90.0f, 523, 0 }, // motorcycles
    {  24.0f, 34.0f,  90.0f, 523, 0 },
    {  38.0f, 52.0f, 180.0f, 487, 0 }, // helicopter on the pad
};
static int s_Revision = 0;

void Hq::Init() {}

void Hq::PlaceNext()
{
    if (CleoFunctions::IS_PLAYER_IN_ANY_CAR(0))
    {
        Menu::ShowNotification("Get out of the car first.", 3000);
        return;
    }
    if (Interior::Inside()) Interior::PlaceReception();
    else Compound::MoveHere();
}

void Hq::Update(int dt)
{
    static int wait = 0;
    if (!Mod::m_HasCleoInitialized || (wait += dt) < 250 || !CleoFunctions::PLAYER_DEFINED(0)) return;
    wait = 0;

    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    const bool moved = s_Revision != Compound::Revision();
    s_Revision = Compound::Revision();

    bool made = false;
    for (Item& it : s_Items)
    {
        float x, y;
        Compound::World(it.x, it.y, x, y);
        const float d = sqrtf((p.x - x) * (p.x - x) + (p.y - y) * (p.y - y));
        if (moved) CleoFunctions::DELETE_CAR(it.handle);
        // released, never deleted, while CJ could be sitting in one
        if (moved || d > 180.0f)
        {
            if (it.handle && CleoFunctions::CAR_EXISTS(it.handle)) CleoFunctions::RELEASE_CAR(it.handle);
            it.handle = 0;
            continue;
        }
        const bool exists = it.handle && CleoFunctions::CAR_EXISTS(it.handle);
        // one new vehicle at a time, and only once there is a yard to stand on
        if (made || exists || d > 110.0f || d < 5.0f || !Compound::Built() || Interior::Inside()) continue;

        CleoFunctions::REQUEST_MODEL(it.model);
        if (!CleoFunctions::HAS_MODEL_LOADED(it.model)) continue;
        it.handle = CleoFunctions::CREATE_PARKED_CAR(it.model, x, y, Compound::Floor() + 0.3f,
                                                     Compound::Heading() + it.heading);
        CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(it.model);
        made = true;
    }
}
