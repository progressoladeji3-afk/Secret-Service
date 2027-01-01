#include "Gym.h"
#include "Compound.h"
#include "Interior.h"
#include "Mod.h"
#include "Team.h"
#include "Menu/Menu.h"
#include "Utils/Branding.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Input.h"

#include "menuvsl/IMenuVSL.h"

#include <cmath>

extern bool* userPaused;
extern bool* codePaused;
extern int (*ScreenGetWidth)();
extern int (*ScreenGetHeight)();

static const int BAG = 18652, BAR = 18653;
static const float FRONT = 30.0f;
static const float BAG_X = 12.6f, HANG = 3.02f;             // metres across, height above the floor upstairs
static const float BAG_R[3] = { 6.4f, 8.4f, 10.4f };
static const float RACK_X = 6.85f, RACK_Z = 0.72f;
static const float RACK_R[2] = { 6.05f, 8.65f };            // CJ's bar, and the agent's

struct Swing { int object; float ax, ay, vx, vy; };          // degrees about the world axes
static Swing s_Bags[3] = {};
static int s_Bars[2] = { 0, 0 };

enum State { RESTING, LIFTING, HOLDING, CURLING, PUTTING };
static State s_State = RESTING;
static int s_Time = 0;
static float s_Where[3] = { 0, 0, 0 };                       // where CJ's bar was left
static bool s_Placed = false;
static int s_Punching = 0;                                   // which punch is playing
static int s_Pressing = 0;
static float s_Agent = 0.0f;

static bool Make(int& object, int model, float x, float y, float z, float heading)
{
    if (object && !CleoFunctions::OBJECT_EXISTS(object)) object = 0;
    if (object) return true;
    CleoFunctions::REQUEST_MODEL(model);
    if (!CleoFunctions::HAS_MODEL_LOADED(model)) return false;
    object = CleoFunctions::CREATE_OBJECT_AT(model, x, y, z, heading);
    CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(model);
    return object != 0;
}

static void Remove(int& object)
{
    if (object) CleoFunctions::DELETE_OBJECT(object);
    object = 0;
}

static void Clear()
{
    for (Swing& b : s_Bags) { Remove(b.object); b.ax = b.ay = b.vx = b.vy = 0.0f; }
    for (int& bar : s_Bars) Remove(bar);
    s_State = RESTING;
    s_Placed = false;
}

static float Level() { return Compound::Floor() + Interior::UPSTAIRS + 0.06f; }

struct Box { float x, y, w, h; };
static void Layout(Box& main, Box& second)
{
    float sx, sy;
    bool measured;
    Input::GetScaleInfo(sx, sy, measured);
    const float sw = ScreenGetWidth ? ScreenGetWidth() / sx : 1080.0f;
    const float sh = ScreenGetHeight ? ScreenGetHeight() / sy : 580.0f;
    main = { sw * 0.5f - 190.0f, sh * 0.48f, 180.0f, 46.0f };
    second = { sw * 0.5f + 10.0f, sh * 0.48f, 180.0f, 46.0f };
}
static bool In(const Box& b, float x, float y) { return x >= b.x && x <= b.x + b.w && y >= b.y && y <= b.y + b.h; }

// what the two buttons say just now, null when not shown
static const char* s_Main = nullptr;
static const char* s_Second = nullptr;

static void Punches(const CVector& player, int actor)
{
    static const char* HITS[] = { "FightA_1", "FightA_2", "FightA_3", "FightA_M", "FightA_G",
                                  "FightB_1", "FightB_2", "FightB_3", "FightB_G",
                                  "FightC_1", "FightC_2", "FightC_3", "FightD_1", "FightD_2", "FightD_3" };
    int now = 0;
    for (int i = 0; i < 15 && !now; ++i)
        if (CleoFunctions::CHAR_PLAYING_ANIM(actor, HITS[i])) now = i + 1;
    const bool hit = now && now != s_Punching;
    s_Punching = now;

    for (int i = 0; i < 3; ++i)
    {
        float x, y;
        Compound::Spot(BAG_X, FRONT + BAG_R[i], x, y);
        const float dx = x - player.x, dy = y - player.y;
        const float d = sqrtf(dx * dx + dy * dy);
        if (d > 1.7f || d < 0.05f) continue;
        Swing& b = s_Bags[i];
        float push = 0.0f;
        if (hit) push = 95.0f;                     // a punch or kick
        else if (d < 0.75f) push = 5.0f;           // shoved by walking into it
        b.vx += push * dy / d;
        b.vy -= push * dx / d;
    }
}

static void Bags(float step)
{
    for (int i = 0; i < 3; ++i)
    {
        Swing& b = s_Bags[i];
        float x, y;
        Compound::Spot(BAG_X, FRONT + BAG_R[i], x, y);
        if (!Make(b.object, BAG, x, y, Level() + HANG, 0.0f)) continue;
        // a damped pendulum
        b.vx += (-22.0f * b.ax - 1.1f * b.vx) * step;
        b.vy += (-22.0f * b.ay - 1.1f * b.vy) * step;
        b.ax += b.vx * step;
        b.ay += b.vy * step;
        b.ax = b.ax > 45.0f ? 45.0f : b.ax < -45.0f ? -45.0f : b.ax;
        b.ay = b.ay > 45.0f ? 45.0f : b.ay < -45.0f ? -45.0f : b.ay;
        if (fabsf(b.ax) + fabsf(b.ay) + fabsf(b.vx) + fabsf(b.vy) > 0.05f)
            CleoFunctions::SET_OBJECT_ROTATION(b.object, b.ax, b.ay, 0.0f);
    }
}

// the bar in someone's hands: just ahead of them at the given height over the feet
static void InHands(int bar, int who, float up)
{
    float x = 0, y = 0, z = 0;
    CleoFunctions::GET_CHAR_COORDINATES(who, &x, &y, &z);
    const float h = CleoFunctions::GET_PLAYER_ACTOR(0) == who ? CleoFunctions::GET_PLAYER_HEADING(0) : Compound::Heading() + 90.0f;
    const float a = h / 57.2958f;
    CleoFunctions::SET_OBJECT_COORDINATES(bar, x - sinf(a) * 0.38f, y + cosf(a) * 0.38f, z - 1.0f + up);
    CleoFunctions::SET_OBJECT_HEADING(bar, h);
}

static void Weights(int dt, const CVector& player, int actor)
{
    float rx, ry;
    Compound::Spot(RACK_X, FRONT + RACK_R[0], rx, ry);
    if (!s_Placed) { s_Where[0] = rx; s_Where[1] = ry; s_Where[2] = Level() - 0.06f + RACK_Z; s_Placed = true; }

    // the agent's set, up and down
    const int agent = Team::Lifter();
    float ax, ay;
    Compound::Spot(RACK_X, FRONT + RACK_R[1], ax, ay);
    if (Make(s_Bars[1], BAR, ax, ay, Level() + RACK_Z, Compound::Heading()))
    {
        CleoFunctions::SET_OBJECT_COLLISION(s_Bars[1], false);
        if (agent && CleoFunctions::CHAR_ALIVE(agent))
        {
            s_Agent += dt / 2600.0f;
            InHands(s_Bars[1], agent, 1.05f + 0.35f * sinf(s_Agent * 6.2832f));
        }
        else
        {
            CleoFunctions::SET_OBJECT_COORDINATES(s_Bars[1], ax, ay, Level() - 0.06f + RACK_Z);
            CleoFunctions::SET_OBJECT_HEADING(s_Bars[1], Compound::Heading());
        }
    }

    if (!Make(s_Bars[0], BAR, s_Where[0], s_Where[1], s_Where[2], Compound::Heading())) return;
    s_Time += dt;
    const float dx = s_Where[0] - player.x, dy = s_Where[1] - player.y;
    const bool beside = dx * dx + dy * dy < 1.6f * 1.6f && fabsf(player.z - 1.0f - Level()) < 1.0f;

    switch (s_State)
    {
        case RESTING:
            if (beside) s_Main = "LIFT WEIGHT";
            break;
        case LIFTING: // from where it lay up to the waist
        {
            const float t = s_Time / 1100.0f;
            if (t >= 1.0f) { s_State = HOLDING; break; }
            InHands(s_Bars[0], actor, 0.25f + 0.65f * t);
            break;
        }
        case HOLDING:
            InHands(s_Bars[0], actor, 0.9f);
            s_Main = "PUSH UP";
            s_Second = "PUT DOWN";
            break;
        case CURLING: // one repetition
        {
            const float t = s_Time / 2000.0f;
            if (t >= 1.0f) { s_State = HOLDING; break; }
            InHands(s_Bars[0], actor, 0.9f + 0.85f * sinf(t * 3.1416f));
            break;
        }
        case PUTTING:
        {
            const float t = s_Time / 900.0f;
            if (t < 1.0f) { InHands(s_Bars[0], actor, 0.9f - 0.68f * t); break; }
            float x = 0, y = 0, z = 0;
            CleoFunctions::GET_CHAR_COORDINATES(actor, &x, &y, &z);
            const float a = CleoFunctions::GET_PLAYER_HEADING(0) / 57.2958f;
            s_Where[0] = x - sinf(a) * 0.6f;
            s_Where[1] = y + cosf(a) * 0.6f;
            s_Where[2] = Level() + 0.2f;
            float hx, hy;
            Compound::Spot(RACK_X, FRONT + RACK_R[0], hx, hy);
            // close to the rack it goes back on it
            if ((s_Where[0] - hx) * (s_Where[0] - hx) + (s_Where[1] - hy) * (s_Where[1] - hy) < 1.5f * 1.5f)
            {
                s_Where[0] = hx; s_Where[1] = hy; s_Where[2] = Level() - 0.06f + RACK_Z;
                CleoFunctions::SET_OBJECT_HEADING(s_Bars[0], Compound::Heading());
            }
            CleoFunctions::SET_OBJECT_COORDINATES(s_Bars[0], s_Where[0], s_Where[1], s_Where[2]);
            s_State = RESTING;
            break;
        }
    }
    CleoFunctions::SET_OBJECT_COLLISION(s_Bars[0], false);
}

static void Press(int button, int actor)
{
    if (button == 1 && s_State == RESTING)
    {
        s_State = LIFTING;
        CleoFunctions::PLAY_ANIM_FROM(actor, "gym_free_pickup", "FREEWEIGHTS", 1100);
    }
    else if (button == 1 && s_State == HOLDING)
    {
        s_State = CURLING;
        CleoFunctions::PLAY_ANIM_FROM(actor, "gym_free_up_smooth", "FREEWEIGHTS", 2000);
    }
    else if (button == 2 && s_State == HOLDING)
    {
        s_State = PUTTING;
        CleoFunctions::PLAY_ANIM_FROM(actor, "gym_free_putdown", "FREEWEIGHTS", 900);
    }
    s_Time = 0;
}

void Gym::Update(int dt)
{
    s_Main = s_Second = nullptr;
    if (!Mod::m_HasCleoInitialized || !CleoFunctions::PLAYER_DEFINED(0)) return;
    if ((userPaused && *userPaused) || (codePaused && *codePaused)) return;

    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    float mx, my;
    Compound::Local(p.x, p.y, mx, my);
    const bool near = Compound::Built() && mx > 0.0f && mx < 20.0f && my > FRONT - 6.0f && my < FRONT + 20.0f;
    if (!near) { Clear(); s_Pressing = 0; return; }

    const int actor = CleoFunctions::GET_PLAYER_ACTOR(0);
    CleoFunctions::ANIMS_READY("FREEWEIGHTS");
    const float step = (dt > 60 ? 60 : dt) / 1000.0f;
    Punches(p, actor);
    Bags(step);
    Weights(dt, p, actor);

    if (Menu::m_Visible) return;
    Box main, second;
    Layout(main, second);
    float tx, ty;
    Input::GetTouchMenu(tx, ty);
    if (Input::IsTouchDown())
    {
        if (!s_Pressing && s_Main && In(main, tx, ty)) s_Pressing = 1;
        if (!s_Pressing && s_Second && In(second, tx, ty)) s_Pressing = 2;
    }
    else
    {
        if (s_Pressing == 1 && s_Main && In(main, tx, ty)) Press(1, actor);
        if (s_Pressing == 2 && s_Second && In(second, tx, ty)) Press(2, actor);
        s_Pressing = 0;
    }
}

void Gym::Draw()
{
    IMenuVSL* mv = reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
    if (!mv || Menu::m_Visible || (userPaused && *userPaused) || (codePaused && *codePaused)) return;

    Box main, second;
    Layout(main, second);
    const CRGBA navy(8, 22, 60, 235), gold(255, 200, 40, 255), white(255, 255, 255, 255);
    mv->SetDrawWithFixedScale(true);
    auto button = [&](const Box& b, const char* label) {
        mv->DrawRect(CVector2D(b.x - 2, b.y - 2), CVector2D(b.w + 4, b.h + 4), gold);
        mv->DrawRect(CVector2D(b.x, b.y), CVector2D(b.w, b.h), navy);
        mv->DrawString(label, CVector2D(b.x + b.w * 0.5f, b.y + b.h * 0.24f), white, ALIGN_CENTER);
    };
    if (s_Main) button(main, s_Main);
    if (s_Second) button(second, s_Second);
}

bool Gym::IsTouching() { return s_Pressing != 0; }
