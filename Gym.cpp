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
static const float RACK_X = 6.85f, RACK_Z = 0.65f;
static const float RACK_R[2] = { 6.05f, 8.65f };            // CJ's bar, and the agent's

struct Swing { int object; float ax, ay, vx, vy; };          // degrees about the world axes
static Swing s_Bags[3] = {};
static int s_Bars[2][2] = { { 0, 0 }, { 0, 0 } };      // a pair each: CJ's and the agent's

enum State { RESTING, LIFTING, HOLDING, CURLING, LOWERING, PUTTING };
static State s_State = RESTING;
static int s_Time = 0;
static int s_Punching = 0;                                   // which punch is playing
static int s_Pressing = 0;
static int s_AgentHas = 0;                                   // the agent holding the second pair
static int s_AgentTime = 0;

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
    for (auto& pair : s_Bars) for (int& bar : pair) Remove(bar);
    s_State = RESTING;
    s_AgentHas = 0;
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

// a pair of dumbbells lying on its rack
static bool OnRack(int set)
{
    bool ready = true;
    for (int hand = 0; hand < 2; ++hand)
    {
        float x, y;
        Compound::Spot(RACK_X - 0.2f + 0.4f * hand, FRONT + RACK_R[set], x, y);
        if (!Make(s_Bars[set][hand], BAR, x, y, Level() - 0.06f + RACK_Z, Compound::Heading())) ready = false;
        else CleoFunctions::SET_OBJECT_COLLISION(s_Bars[set][hand], false);
    }
    return ready;
}

// into their hands, the way the game's own gym does it
static void TakeUp(int set, int who)
{
    CleoFunctions::HOLD_OBJECT(who, s_Bars[set][1], 6);
    CleoFunctions::HOLD_OBJECT_LEFT(who, s_Bars[set][0]);
}

static void PutBack(int set)
{
    for (int& bar : s_Bars[set]) Remove(bar);
    OnRack(set);
}

static void Weights(int dt, const CVector& player, int actor)
{
    // the agent's set
    if (OnRack(1))
    {
        const int agent = Team::Lifter();
        if (agent && CleoFunctions::CHAR_ALIVE(agent))
        {
            if (agent != s_AgentHas) { TakeUp(1, agent); s_AgentHas = agent; s_AgentTime = 0; }
            if ((s_AgentTime -= dt) <= 0)
            {
                s_AgentTime = 4200;
                CleoFunctions::PLAY_ANIM_FROM(agent, "gym_free_A", "FREEWEIGHTS", 4000);
            }
        }
        else if (s_AgentHas) { s_AgentHas = 0; PutBack(1); }
    }

    if (!OnRack(0)) return;
    float rx, ry;
    Compound::Spot(RACK_X, FRONT + RACK_R[0], rx, ry);
    const float dx = rx - player.x, dy = ry - player.y;
    const bool beside = dx * dx + dy * dy < 1.5f * 1.5f && fabsf(player.z - 1.0f - Level()) < 1.0f;
    s_Time += dt;

    switch (s_State)
    {
        case RESTING:
            if (beside) s_Main = "PICK UP WEIGHTS";
            break;
        case LIFTING: // bend for them, then they are in his hands
            if (s_Time >= 900) { TakeUp(0, actor); s_State = HOLDING; }
            break;
        case HOLDING:
            s_Main = "CURL";
            if (beside) s_Second = "PUT DOWN";
            break;
        case CURLING:
            if (s_Time >= 1500) { s_State = LOWERING; s_Time = 0; CleoFunctions::PLAY_ANIM_FROM(actor, "gym_free_down", "FREEWEIGHTS", 1300); }
            break;
        case LOWERING:
            if (s_Time >= 1300) s_State = HOLDING;
            break;
        case PUTTING:
            if (s_Time >= 900) { PutBack(0); s_State = RESTING; }
            break;
    }
}

static void Press(int button, int actor)
{
    if (button == 1 && s_State == RESTING)
    {
        float x, y;
        Compound::Spot(RACK_X, FRONT + RACK_R[0], x, y);
        const CVector p = CleoFunctions::GET_PLAYER_POSITION();
        CleoFunctions::SET_CHAR_HEADING(actor, atan2f(-(x - p.x), y - p.y) * 57.2958f);
        s_State = LIFTING;
        CleoFunctions::PLAY_ANIM_FROM(actor, "gym_free_pickup", "FREEWEIGHTS", 1100);
    }
    else if (button == 1 && s_State == HOLDING)
    {
        s_State = CURLING;
        CleoFunctions::PLAY_ANIM_FROM(actor, "gym_free_up_smooth", "FREEWEIGHTS", 1500);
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
