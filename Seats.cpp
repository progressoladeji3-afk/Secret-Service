#include "Seats.h"
#include "Compound.h"
#include "Interior.h"
#include "Mod.h"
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

// metres across, back from the glass, upstairs, facing (0 looks away from the glass)
struct Seat { float x, back; bool up; float heading; };
static const Seat SEATS[] = {
    // reception: the two-seater and the two sofas
    {   0.6f,  6.5f,  false,   0.0f }, {  1.3f,   6.5f,  false,   0.0f },
    { -2.45f,  4.0f,  false, 270.0f }, { -2.45f,  4.7f,  false, 270.0f }, { -2.45f,  5.4f, false, 270.0f },
    {  2.45f,  4.0f,  false,  90.0f }, {  2.45f,  4.7f,  false,  90.0f }, {  2.45f,  5.4f, false,  90.0f },
    // canteen
    { 16.45f, 2.88f,  false,   0.0f }, { 15.55f,  4.32f, false, 180.0f }, { 16.45f, 6.9f,  false, 180.0f },
    { 15.55f, 10.48f, false,   0.0f }, { 16.45f, 11.92f, false, 180.0f },
    // briefing
    { -9.33f,  3.0f,  true,    0.0f }, { -10.17f, 3.0f,  true,    0.0f }, { -6.83f, 3.0f,  true,    0.0f },
    { -7.67f,  5.0f,  true,    0.0f }, { -10.17f, 7.0f,  true,    0.0f }, { -6.83f, 7.0f,  true,    0.0f },
    // administration and communications
    {  -8.0f,  7.8f,  false, 180.0f }, { 19.15f,  7.8f,  true,  180.0f },
};
static const int COUNT = sizeof(SEATS) / sizeof(SEATS[0]);

static int s_Sitting = -1, s_Near = -1;
static int s_Again = 0, s_Pressing = 0;
static CVector s_Before = { 0, 0, 0 };

struct Box { float x, y, w, h; };
static Box Button()
{
    float sx, sy;
    bool measured;
    Input::GetScaleInfo(sx, sy, measured);
    const float sw = ScreenGetWidth ? ScreenGetWidth() / sx : 1080.0f;
    const float sh = ScreenGetHeight ? ScreenGetHeight() / sy : 580.0f;
    return { sw * 0.5f - 90.0f, sh * 0.55f, 180.0f, 46.0f };
}
static bool In(const Box& b, float x, float y) { return x >= b.x && x <= b.x + b.w && y >= b.y && y <= b.y + b.h; }

static void Sit(int i, int actor)
{
    const Seat& seat = SEATS[i];
    s_Before = CleoFunctions::GET_PLAYER_POSITION();
    float x, y;
    Compound::Spot(seat.x, 30.0f + seat.back, x, y);
    CleoFunctions::MOVE_CHAR(actor, x, y, Compound::Floor() + 0.06f + (seat.up ? Interior::UPSTAIRS : 0.0f));
    CleoFunctions::SET_CHAR_HEADING(actor, Compound::Heading() + seat.heading);
    CleoFunctions::SEAT(actor);
    s_Sitting = i;
    s_Again = 0;
}

static void Stand(int actor)
{
    CleoFunctions::UNSEAT(actor);
    CleoFunctions::PLAY_ANIM_FROM(actor, "IDLE_stance", "PED", 200);
    CleoFunctions::MOVE_CHAR(actor, s_Before.x, s_Before.y, s_Before.z - 1.0f);
    s_Sitting = -1;
}

void Seats::Update(int dt)
{
    s_Near = -1;
    if (!Mod::m_HasCleoInitialized || !CleoFunctions::PLAYER_DEFINED(0)) return;
    if ((userPaused && *userPaused) || (codePaused && *codePaused)) return;

    const int actor = CleoFunctions::GET_PLAYER_ACTOR(0);
    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    if (s_Sitting >= 0)
    {
        if (!CleoFunctions::CHAR_ALIVE(actor) || !Interior::Inside()) { CleoFunctions::UNSEAT(actor); s_Sitting = -1; return; }
        CleoFunctions::ANIMS_READY("INT_OFFICE");
        if ((s_Again -= dt) <= 0) { s_Again = 3000; CleoFunctions::PLAY_ANIM_LOOP(actor, "OFF_Sit_Idle_Loop", "INT_OFFICE"); }
    }
    else if (Interior::Inside())
    {
        CleoFunctions::ANIMS_READY("INT_OFFICE");
        float mx, my;
        Compound::Local(p.x, p.y, mx, my);
        const float height = p.z - 1.0f - Compound::Floor();
        float best = 0.9f;
        for (int i = 0; i < COUNT; ++i)
        {
            const Seat& s = SEATS[i];
            const float d = hypotf(mx - s.x, my - 30.0f - s.back);
            if (d < best && fabsf(height - (s.up ? Interior::UPSTAIRS : 0.0f)) < 1.0f) { best = d; s_Near = i; }
        }
    }

    if (Menu::m_Visible) { s_Pressing = 0; return; }
    const Box box = Button();
    const bool shown = s_Sitting >= 0 || s_Near >= 0;
    float tx, ty;
    Input::GetTouchMenu(tx, ty);
    if (Input::IsTouchDown())
    {
        if (shown && In(box, tx, ty)) s_Pressing = 1;
        return;
    }
    if (s_Pressing && shown && In(box, tx, ty))
    {
        if (s_Sitting >= 0) Stand(actor);
        else Sit(s_Near, actor);
    }
    s_Pressing = 0;
}

void Seats::Draw()
{
    IMenuVSL* mv = reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
    if (!mv || Menu::m_Visible || (userPaused && *userPaused) || (codePaused && *codePaused)) return;
    if (s_Sitting < 0 && s_Near < 0) return;
    const Box b = Button();
    const CRGBA navy(8, 22, 60, 235), gold(255, 200, 40, 255), white(255, 255, 255, 255);
    mv->SetDrawWithFixedScale(true);
    mv->DrawRect(CVector2D(b.x - 2, b.y - 2), CVector2D(b.w + 4, b.h + 4), gold);
    mv->DrawRect(CVector2D(b.x, b.y), CVector2D(b.w, b.h), navy);
    mv->DrawString(s_Sitting >= 0 ? "STAND UP" : "SIT", CVector2D(b.x + b.w * 0.5f, b.y + b.h * 0.24f), white, ALIGN_CENTER);
}

bool Seats::IsTouching() { return s_Pressing != 0; }
