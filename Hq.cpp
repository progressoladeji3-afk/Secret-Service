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
    { -24.0f, 18.0f, -90.0f, 490, 0 },
    {  24.0f, 18.0f,  90.0f, 490, 0 },
    { -21.7f, 60.0f, 180.0f, 487, 0 }, // helicopter on the roof pad
};
static int s_Revision = 0;

// The motor pool: now and then an agent takes the right-hand SUV out of the
// gate, and later drives it back and reverses into its bay.
static const int POOL = 1; // index in s_Items
static const int POOL_MODEL = 286;
struct Point { float x, y; }; // compound frame
static const Point OUT_PATH[] = { { 24, 18 }, { 8, 18 }, { 3, 15 }, { 0, 10 }, { 0, -16 } };
static const Point IN_PATH[] = { { 0, -16 }, { 0, 10 }, { -2, 15 }, { -7, 18 } };
static const Point REVERSE_PATH[] = { { -7, 18 }, { 24, 18 } };
static const float DRIVE_SPEED = 4.0f, REVERSE_SPEED = 2.5f; // metres per second

enum class Pool { Parked, Boarding, Leaving, Away, Entering, Reversing, Alighting, WalkingIn };
static Pool s_Phase = Pool::Parked;
static int s_Driver = 0, s_Time = 25000, s_Leg = 0, s_Walk = 0;
static float s_Done = 0.0f, s_Face = 0.0f;

static float Gap(float ax, float ay, float bx, float by) { return sqrtf((ax - bx) * (ax - bx) + (ay - by) * (ay - by)); }

static void Begin(Pool phase, int ms)
{
    s_Phase = phase;
    s_Time = ms;
    s_Leg = 0;
    s_Done = 0.0f;
}

static void DropDriver()
{
    if (s_Driver && CleoFunctions::CHAR_EXISTS(s_Driver)) CleoFunctions::DELETE_CHAR(s_Driver);
    s_Driver = 0;
}

static bool MakeDriver(float lx, float ly)
{
    CleoFunctions::REQUEST_MODEL(POOL_MODEL);
    if (!CleoFunctions::HAS_MODEL_LOADED(POOL_MODEL)) return false;
    float x, y;
    Compound::World(lx, ly, x, y);
    s_Driver = CleoFunctions::CREATE_CHAR(4, POOL_MODEL, x, y, Compound::Floor() + 0.06f, Compound::Heading());
    CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(POOL_MODEL);
    return s_Driver != 0;
}

// Moves the car along a path; true once it reaches the end
static bool Follow(int car, const Point* path, int count, float speed, bool reverse, int dt)
{
    float ax, ay, bx, by;
    Compound::World(path[s_Leg].x, path[s_Leg].y, ax, ay);
    Compound::World(path[s_Leg + 1].x, path[s_Leg + 1].y, bx, by);
    const float length = Gap(ax, ay, bx, by);
    s_Done += speed * dt / 1000.0f;
    const float t = s_Done >= length ? 1.0f : s_Done / length;

    // turn gradually towards the direction of travel
    float want = atan2f(-(bx - ax), by - ay) * 57.2958f + (reverse ? 180.0f : 0.0f);
    float turn = fmodf(want - s_Face + 540.0f, 360.0f) - 180.0f;
    const float most = 110.0f * dt / 1000.0f;
    s_Face += turn > most ? most : turn < -most ? -most : turn;

    CleoFunctions::MOVE_CAR(car, ax + (bx - ax) * t, ay + (by - ay) * t, Compound::Floor(), s_Face);
    if (t < 1.0f) return false;
    s_Done = 0.0f;
    if (++s_Leg < count - 1) return false;
    s_Leg = 0;
    return true;
}

static void MotorPool(int dt)
{
    if (!Mod::m_HasCleoInitialized || !CleoFunctions::PLAYER_DEFINED(0) || !Compound::Built()) return;
    if (dt > 100) dt = 100;
    Item& it = s_Items[POOL];
    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    const int cj = CleoFunctions::GET_PLAYER_ACTOR(0);
    float hx, hy;
    Compound::World(0.0f, 20.0f, hx, hy);
    const float home = Gap(p.x, p.y, hx, hy);
    const bool exists = it.handle && CleoFunctions::CAR_EXISTS(it.handle);

    if (home > 90.0f || (exists && CleoFunctions::CHAR_IN_CAR(cj, it.handle)))
    {
        // CJ has left, or has taken this car himself: forget the trip
        if (s_Phase != Pool::Parked)
        {
            DropDriver();
            if (s_Phase != Pool::Away && s_Phase != Pool::Boarding && exists && home > 90.0f)
            {
                CleoFunctions::RELEASE_CAR(it.handle);
                it.handle = 0;
            }
        }
        Begin(Pool::Parked, 30000);
        return;
    }
    if (s_Phase != Pool::Parked && s_Phase != Pool::Away && s_Phase != Pool::WalkingIn && (!exists || !CleoFunctions::CHAR_ALIVE(s_Driver)))
    {
        DropDriver();
        Begin(Pool::Parked, 30000);
        return;
    }

    float cx = 0, cy = 0, cz = 0;
    if (exists) CleoFunctions::CAR_COORDINATES(it.handle, &cx, &cy, &cz);
    const bool blocked = exists && Gap(p.x, p.y, cx, cy) < 4.5f; // wait for CJ to get out of the way
    if (s_Time > 0) s_Time -= dt;

    switch (s_Phase)
    {
        case Pool::Parked:
            if (s_Time > 0 || !exists || home > 55.0f || blocked) return;
            if (MakeDriver(16.0f, 24.0f))
            {
                CleoFunctions::BOARD_CAR(s_Driver, it.handle, 9000);
                Begin(Pool::Boarding, 10000);
            }
            return;
        case Pool::Boarding:
            if (!CleoFunctions::CHAR_IN_CAR(s_Driver, it.handle))
            {
                if (s_Time <= 0) CleoFunctions::WARP_INTO_CAR(s_Driver, it.handle);
                return;
            }
            s_Face = Compound::Heading() + 90.0f; // as it is parked
            Begin(Pool::Leaving, 0);
            return;
        case Pool::Leaving:
            if (blocked || !Follow(it.handle, OUT_PATH, 5, DRIVE_SPEED, false, dt)) return;
            CleoFunctions::DRIVE_OFF(it.handle);
            CleoFunctions::RELEASE_CAR(it.handle);
            CleoFunctions::RELEASE_CHAR(s_Driver);
            it.handle = 0;
            s_Driver = 0;
            Begin(Pool::Away, 30000);
            return;
        case Pool::Away:
        {
            float ex, ey;
            Compound::World(IN_PATH[0].x, IN_PATH[0].y, ex, ey);
            if (s_Time > 0 || home > 55.0f || Gap(p.x, p.y, ex, ey) < 12.0f) return;
            CleoFunctions::REQUEST_MODEL(it.model);
            if (!CleoFunctions::HAS_MODEL_LOADED(it.model) || !MakeDriver(IN_PATH[0].x - 4.0f, IN_PATH[0].y)) return;
            s_Face = Compound::Heading();
            it.handle = CleoFunctions::CREATE_PARKED_CAR(it.model, ex, ey, Compound::Floor() + 0.3f, s_Face);
            CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(it.model);
            CleoFunctions::WARP_INTO_CAR(s_Driver, it.handle);
            Begin(Pool::Entering, 0);
            return;
        }
        case Pool::Entering:
            if (!blocked && Follow(it.handle, IN_PATH, 4, DRIVE_SPEED, false, dt)) Begin(Pool::Reversing, 0);
            return;
        case Pool::Reversing:
            if (blocked || !Follow(it.handle, REVERSE_PATH, 2, REVERSE_SPEED, true, dt)) return;
            CleoFunctions::LEAVE_CAR(s_Driver, it.handle);
            Begin(Pool::Alighting, 3000);
            return;
        case Pool::Alighting:
            if (s_Time > 0) return;
            s_Walk = 0;
            Begin(Pool::WalkingIn, 12000);
            return;
        case Pool::WalkingIn:
        {
            float dx, dy, x = 0, y = 0, z = 0;
            Compound::World(0.0f, 45.0f, dx, dy); // the entrance
            if (CleoFunctions::CHAR_ALIVE(s_Driver)) CleoFunctions::GET_CHAR_COORDINATES(s_Driver, &x, &y, &z);
            if (s_Time <= 0 || Gap(x, y, dx, dy) < 1.5f)
            {
                DropDriver();
                Begin(Pool::Parked, 30000);
            }
            else if ((s_Walk -= dt) <= 0)
            {
                s_Walk = 6000;
                CleoFunctions::WALK_TO(s_Driver, dx, dy, Compound::Floor() + 1.0f);
            }
            return;
        }
    }
}

bool Hq::CarNear(float x, float y, float range)
{
    const Item& it = s_Items[POOL];
    if (s_Phase != Pool::Leaving && s_Phase != Pool::Entering) return false;
    if (!it.handle || !CleoFunctions::CAR_EXISTS(it.handle)) return false;
    float cx = 0, cy = 0, cz = 0;
    CleoFunctions::CAR_COORDINATES(it.handle, &cx, &cy, &cz);
    return Gap(x, y, cx, cy) < range;
}

void Hq::Init() {}

void Hq::PlaceNext()
{
    if (CleoFunctions::IS_PLAYER_IN_ANY_CAR(0))
    {
        Menu::ShowNotification("Get out of the car first.", 3000);
        return;
    }
    Compound::MoveHere();
}

void Hq::Update(int dt)
{
    MotorPool(dt);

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
        // the motor pool looks after its own car while a trip is under way
        if (&it == &s_Items[POOL] && s_Phase != Pool::Parked) continue;
        const bool exists = it.handle && CleoFunctions::CAR_EXISTS(it.handle);
        // one new vehicle at a time, and only once there is a yard to stand on
        if (made || exists || d > 110.0f || d < 5.0f || !Compound::Built() || Interior::Inside()) continue;

        CleoFunctions::REQUEST_MODEL(it.model);
        if (!CleoFunctions::HAS_MODEL_LOADED(it.model)) continue;
        const float up = it.model == 487 ? 8.8f : 0.0f; // the roof pad
        it.handle = CleoFunctions::CREATE_PARKED_CAR(it.model, x, y, Compound::Floor() + up + 0.3f,
                                                     Compound::Heading() + it.heading);
        CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(it.model);
        made = true;
    }
}
