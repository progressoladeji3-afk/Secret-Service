#include "Lift.h"
#include "Compound.h"
#include "Interior.h"
#include "Mod.h"
#include "Utils/CleoFunctions.h"

#include <cmath>

// the shaft in building.py: across -5.75..-3.75, 8.3..10.5 back from the glass
static const int CAB = 18633, DOOR = 18650;
static const float X = -4.75f, CAB_R = 9.4f, FRONT = 30.0f;
static const float DOOR_R[2] = { 8.38f, 10.42f };   // downstairs opens at the front, upstairs at the back
static const float LEVEL[2] = { 0.06f, 4.4f };
static const float SPEED = 1.5f;                    // metres a second

static int s_Cab = 0, s_Doors[2] = { 0, 0 };
static float s_Height = 0.06f;                      // cab floor above the ground floor
static float s_Open[2] = { 0.0f, 0.0f };
static int s_Target = 0;
static bool s_Riding = false, s_Armed = true;
static int s_Wait = 0;

static bool Make(int& object, int model, float x, float y, float z)
{
    if (object && !CleoFunctions::OBJECT_EXISTS(object)) object = 0;
    if (object) return true;
    CleoFunctions::REQUEST_MODEL(model);
    if (!CleoFunctions::HAS_MODEL_LOADED(model)) return false;
    object = CleoFunctions::CREATE_OBJECT_AT(model, x, y, z, Compound::Heading());
    CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(model);
    return object != 0;
}

static void Clear()
{
    int* objects[] = { &s_Cab, &s_Doors[0], &s_Doors[1] };
    for (int* object : objects)
    {
        if (*object) CleoFunctions::DELETE_OBJECT(*object);
        *object = 0;
    }
    s_Height = LEVEL[0];
    s_Open[0] = s_Open[1] = 0.0f;
    s_Target = 0;
    s_Riding = false;
}

void Lift::Update(int dt)
{
    if (!Mod::m_HasCleoInitialized || !CleoFunctions::PLAYER_DEFINED(0)) return;
    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    float mx, my;
    Compound::Local(p.x, p.y, mx, my);
    if (!Compound::Built() || fabsf(mx - X) > 25.0f || fabsf(my - FRONT - CAB_R) > 30.0f) { Clear(); return; }

    const float step = (dt > 100 ? 100 : dt) / 1000.0f;
    const float ground = Compound::Floor();
    const float feet = p.z - 1.0f - ground;
    const float r = my - FRONT;
    const int level = feet > 2.2f ? 1 : 0;

    const bool inCab = fabsf(mx - X) < 0.9f && r > 8.45f && r < 10.35f && fabsf(feet - s_Height) < 1.0f;
    const bool atDoor = !inCab && fabsf(mx - X) < 1.6f && fabsf(r - DOOR_R[level]) < 2.0f && fabsf(feet - LEVEL[level]) < 1.0f &&
                        (level ? r > DOOR_R[1] - 0.4f : r < DOOR_R[0] + 0.4f);
    if (!inCab) s_Armed = true;

    const bool arrived = fabsf(s_Height - LEVEL[s_Target]) < 0.01f;
    const bool closed = s_Open[0] < 0.02f && s_Open[1] < 0.02f;

    if (!s_Riding)
    {
        if (inCab && s_Armed && arrived)
        {
            // a moment to step fully in, then off we go
            if ((s_Wait += dt) > 900) { s_Riding = true; s_Armed = false; s_Target = 1 - s_Target; s_Wait = 0; }
        }
        else s_Wait = 0;
        if (atDoor) s_Target = level; // call it
    }

    const bool there = fabsf(s_Height - LEVEL[s_Target]) < 0.01f;
    for (int i = 0; i < 2; ++i)
    {
        const bool want = !s_Riding && there && s_Target == i && (atDoor || inCab);
        s_Open[i] += (want ? 1.6f : -1.6f) * step;
        s_Open[i] = s_Open[i] < 0.0f ? 0.0f : s_Open[i] > 1.0f ? 1.0f : s_Open[i];
    }

    // move once the doors are shut
    if (closed && !there)
    {
        const float d = LEVEL[s_Target] - s_Height;
        const float move = SPEED * step;
        s_Height = fabsf(d) <= move ? LEVEL[s_Target] : s_Height + (d > 0 ? move : -move);
        if (s_Riding)
        {
            float x, y;
            Compound::Spot(mx, my, x, y);
            CleoFunctions::MOVE_CHAR(CleoFunctions::GET_PLAYER_ACTOR(0), x, y, ground + s_Height + 0.03f);
        }
    }
    else if (there) s_Riding = false;

    float x, y;
    Compound::Spot(X, FRONT + CAB_R, x, y);
    if (Make(s_Cab, CAB, x, y, ground + s_Height)) CleoFunctions::SET_OBJECT_COORDINATES(s_Cab, x, y, ground + s_Height);
    for (int i = 0; i < 2; ++i)
    {
        // the lower door lifts away, the upper one drops into the floor
        const float z = ground + LEVEL[i] + (i ? -3.9f : 3.9f) * s_Open[i];
        Compound::Spot(X, FRONT + DOOR_R[i], x, y);
        if (Make(s_Doors[i], DOOR, x, y, z)) CleoFunctions::SET_OBJECT_COORDINATES(s_Doors[i], x, y, z);
    }
}
