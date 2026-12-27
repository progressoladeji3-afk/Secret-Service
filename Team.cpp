#include "Team.h"
#include "Mod.h"
#include "Ops.h"
#include "Menu/Menu.h"
#include "Utils/Audio.h"
#include "Utils/Branding.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Input.h"
#include "Utils/Log.h"

#include "menuvsl/IMenuVSL.h"

#include <cmath>
#include <cstdlib>

extern bool* userPaused;
extern bool* codePaused;
extern int (*ScreenGetWidth)();
extern int (*ScreenGetHeight)();

struct Member { int model; float dx, dy, heading; bool receptionist; int handle; };
struct Site { float x, y, z; Member* members; int count; bool spawned; };

// Ped models: 165/166 agents in black suits, 163/164 dark security suits,
// 285 tactical team, 150 business woman (receptionist)
static Member HQ_MEMBERS[] = {
    { 150,  0.0f,  3.2f, 180.0f, true,  0 },
    { 166, -5.0f,  1.5f, 250.0f, false, 0 },
    { 165,  5.0f,  2.0f, 110.0f, false, 0 },
    { 163, -7.0f, -3.0f, 300.0f, false, 0 },
    { 164,  6.5f, -3.5f,  60.0f, false, 0 },
    { 166,  2.5f, -6.0f,   0.0f, false, 0 },
};
static Member SQUARE_MEMBERS[] = {
    { 166,  -8.0f,   4.0f,  90.0f, false, 0 },
    { 165,   9.0f,   3.0f, 270.0f, false, 0 },
    { 163,  -4.0f, -11.0f,   0.0f, false, 0 },
    { 164,   6.0f,  12.0f, 180.0f, false, 0 },
    { 166, -15.0f,  -6.0f, 320.0f, false, 0 },
    { 285,  16.0f,  -8.0f,  45.0f, false, 0 },
};
static Site s_HQ = { 1481.0f, -1771.0f, 18.8f, HQ_MEMBERS, 6, false };
static Site s_Square = { 1479.0f, -1673.0f, 13.1f, SQUARE_MEMBERS, 6, false };

static const char* CHAT[5][2] = {
    { "Agent: Keep your eyes on the hands.",   "You: Understood." },
    { "Agent: Quiet shift. Let's keep it so.", "You: Stay sharp." },
    { "Agent: North side clear. Your sector?", "You: All clear." },
    { "Agent: First week? Trust your training.", "You: Thanks." },
    { "Agent: HQ coffee is still terrible.",   "You: I'll bring my own." },
};

static int s_Near = 0;        // handle of the agent close enough to talk to
static int s_TalkTime = 0;    // subtitles on screen
static int s_Line = 0;
static bool s_Pressing = false;

static bool Paused() { return (userPaused && *userPaused) || (codePaused && *codePaused); }

static void Button(float& x, float& y, float& w, float& h)
{
    float sx, sy;
    bool measured;
    Input::GetScaleInfo(sx, sy, measured);
    const float sw = ScreenGetWidth ? ScreenGetWidth() / sx : 1080.0f;
    const float sh = ScreenGetHeight ? ScreenGetHeight() / sy : 580.0f;
    w = 170.0f; h = 46.0f;
    x = sw * 0.5f - w * 0.5f;
    y = sh * 0.66f;
}

static void Despawn(Site& s)
{
    for (int i = 0; i < s.count; ++i)
    {
        Member& m = s.members[i];
        if (m.handle && CleoFunctions::CHAR_EXISTS(m.handle)) CleoFunctions::DELETE_CHAR(m.handle);
        m.handle = 0;
    }
    s.spawned = false;
}

static void Spawn(Site& s, bool agents)
{
    for (int i = 0; i < s.count; ++i)
        CleoFunctions::REQUEST_MODEL(s.members[i].model);
    for (int i = 0; i < s.count; ++i)
        if (!CleoFunctions::HAS_MODEL_LOADED(s.members[i].model)) return; // try again next frame

    for (int i = 0; i < s.count; ++i)
    {
        Member& m = s.members[i];
        if (!m.receptionist && !agents) continue;
        const float x = s.x + m.dx, y = s.y + m.dy;
        float z = CleoFunctions::GROUND_Z(x, y, s.z + 2.0f);
        if (fabsf(z - s.z) > 4.0f) z = s.z;
        m.handle = CleoFunctions::CREATE_CHAR(m.receptionist ? 5 : 4, m.model, x, y, z, m.heading);
    }
    for (int i = 0; i < s.count; ++i)
        CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(s.members[i].model);
    s.spawned = true;
    Log::Info("Team: agents placed");
}

static float Distance(const CVector& p, float x, float y)
{
    const float dx = p.x - x, dy = p.y - y;
    return sqrtf(dx * dx + dy * dy);
}

void Team::Update(int dt)
{
    if (!Mod::m_HasCleoInitialized || Paused() || !CleoFunctions::PLAYER_DEFINED(0)) return;

    const CVector player = CleoFunctions::GET_PLAYER_POSITION();

    // Headquarters is always staffed; agents only appear there once you have joined
    static bool hqHasAgents = false;
    const float hq = Distance(player, s_HQ.x, s_HQ.y);
    if (s_HQ.spawned && (hq > 90.0f || hqHasAgents != Mod::m_IsAgent)) Despawn(s_HQ);
    if (!s_HQ.spawned && hq < 60.0f) { hqHasAgents = Mod::m_IsAgent; Spawn(s_HQ, Mod::m_IsAgent); }

    // The job site is staffed while you have the assignment
    const float sq = Distance(player, s_Square.x, s_Square.y);
    if (s_Square.spawned && (sq > 90.0f || (!Ops::OnSite() && sq > 45.0f))) Despawn(s_Square);
    if (!s_Square.spawned && Ops::OnSite() && sq < 80.0f) Spawn(s_Square, true);

    // Who is close enough to talk to
    s_Near = 0;
    Site* sites[2] = { &s_HQ, &s_Square };
    if (Mod::m_IsAgent && !Menu::m_Visible && !CleoFunctions::IS_PLAYER_IN_ANY_CAR(0))
        for (Site* s : sites)
            for (int i = 0; i < s->count && s->spawned && !s_Near; ++i)
            {
                const Member& m = s->members[i];
                if (m.receptionist || !m.handle || !CleoFunctions::CHAR_EXISTS(m.handle)) continue;
                float x = 0, y = 0, z = 0;
                CleoFunctions::GET_CHAR_COORDINATES(m.handle, &x, &y, &z);
                if (Distance(player, x, y) < 2.5f && fabsf(player.z - z) < 2.0f)
                {
                    s_Near = m.handle;
                }
            }

    if (s_TalkTime > 0) s_TalkTime -= dt;

    if (!s_Near || s_TalkTime > 0 || Ops::WindowOpen()) { s_Pressing = false; return; }

    float tx, ty, x, y, w, h;
    Input::GetTouchMenu(tx, ty);
    Button(x, y, w, h);
    const bool inside = tx >= x && tx <= x + w && ty >= y && ty <= y + h;
    if (Input::IsTouchDown())
    {
        if (inside) s_Pressing = true;
    }
    else if (s_Pressing)
    {
        s_Pressing = false;
        if (!inside) return;

        float ax = 0, ay = 0, az = 0;
        CleoFunctions::GET_CHAR_COORDINATES(s_Near, &ax, &ay, &az);
        CleoFunctions::SET_CHAR_HEADING(s_Near, atan2f(-(player.x - ax), player.y - ay) * 57.2958f);

        s_Line = rand() % 5;
        s_TalkTime = 7000;
        const std::string n = std::to_string(s_Line + 1);
        Audio::Say(("chat" + n).c_str());
        Audio::Say(("reply" + n).c_str());
    }
}

bool Team::IsTouching() { return s_Pressing; }

void Team::Draw()
{
    IMenuVSL* mv = reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
    if (!mv || Menu::m_Visible || Paused() || Ops::WindowOpen()) return;
    if (!s_Near && s_TalkTime <= 0) return;

    float x, y, w, h;
    Button(x, y, w, h);
    const CRGBA navy(8, 22, 60, 240), gold(255, 200, 40, 255), white(255, 255, 255, 255);
    mv->SetDrawWithFixedScale(true);

    if (s_TalkTime > 0)
    {
        mv->DrawRect(CVector2D(x - 165, y - 24), CVector2D(w + 330, 70), navy);
        mv->DrawRect(CVector2D(x - 165, y - 24), CVector2D(w + 330, 2), gold);
        mv->DrawString(CHAT[s_Line][0], CVector2D(x + w * 0.5f, y - 16), white, ALIGN_CENTER);
        mv->DrawString(std::string("~y~") + CHAT[s_Line][1], CVector2D(x + w * 0.5f, y + 14), gold, ALIGN_CENTER);
        return;
    }
    mv->DrawRect(CVector2D(x - 2, y - 2), CVector2D(w + 4, h + 4), gold);
    mv->DrawRect(CVector2D(x, y), CVector2D(w, h), navy);
    mv->DrawString("~w~TALK", CVector2D(x + w * 0.5f, y + 12), white, ALIGN_CENTER);
}
