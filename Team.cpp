#include "Team.h"
#include "Mod.h"
#include "Ops.h"
#include "Interior.h"
#include "Compound.h"
#include "Menu/Menu.h"
#include "Utils/Audio.h"
#include "Utils/Branding.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Input.h"
#include "Utils/Log.h"

#include "menuvsl/IMenuVSL.h"

#include <cmath>
#include <cstdlib>
#include <string>

extern bool* userPaused;
extern bool* codePaused;
extern int (*ScreenGetWidth)();
extern int (*ScreenGetHeight)();

struct Member
{
    int model; float dx, dy, heading; bool receptionist;
    int handle; int busy; // ms until free to do something else
};
struct Site { float x, y, z; Member* members; int count; bool spawned; int area; };

// Ped models: 165/166 agents in black suits, 163/164 dark security suits,
// 285 tactical team, 150 business woman (receptionist)
static Member HQ_MEMBERS[] = {
    { 166, 0.0f, 0.0f, 0.0f, false },
    { 165, 0.0f, 0.0f, 0.0f, false },
    { 163, 0.0f, 0.0f, 0.0f, false },
    { 286, 0.0f, 0.0f, 0.0f, false },
    { 166, 0.0f, 0.0f, 0.0f, false },
    { 285, 0.0f, 0.0f, 0.0f, false },
    { 165, 0.0f, 0.0f, 0.0f, false },
    { 163, 0.0f, 0.0f, 0.0f, false },
    { 286, 0.0f, 0.0f, 0.0f, false },
    { 166, 0.0f, 0.0f, 0.0f, false },
};
static const int HQ_COUNT = 10;
// Posts in the compound: x, y, facing (see Compound.h)
static const float HQ_POSTS[HQ_COUNT][3] = {
    {  -4.5f, 22.0f, 180.0f }, // drive, facing the gate
    {   4.5f, 22.0f, 180.0f },
    {  -4.0f, 24.0f, 270.0f }, // drive
    {   4.0f, 40.0f, 180.0f }, // by the door
    { -15.0f, 30.0f,  90.0f }, // yards
    {  15.0f, 30.0f, 270.0f },
    {  -2.0f,  6.0f,   0.0f }, // these four stroll out of the gate and back
    {   2.0f, 10.0f,   0.0f },
    {  -9.0f, 34.0f,   0.0f },
    {   9.0f, 34.0f,   0.0f },
};
// The other end of each stroll (the first six stay near their posts)
static const float HQ_STROLL[4][2] = { { -2.0f, -9.0f }, { 2.0f, -9.0f }, { 9.0f, 34.0f }, { -9.0f, 34.0f } };
static bool s_Out[4] = {};

static Member SQUARE_MEMBERS[] = {
    { 166,  -8.0f,   4.0f,  90.0f, false },
    { 165,   9.0f,   3.0f, 270.0f, false },
    { 163,  -4.0f, -11.0f,   0.0f, false },
    { 286,   6.0f,  12.0f, 180.0f, false },
    { 166, -15.0f,  -6.0f, 320.0f, false },
    { 285,  16.0f,  -8.0f,  45.0f, false },
};
// The staff inside the building: the receptionist, then those who walk
static Member LOBBY_MEMBERS[] = {
    { 150, 0.0f, 0.0f, 0.0f, true  },
    { 166, 0.0f, 0.0f, 0.0f, false },
    { 165, 0.0f, 0.0f, 0.0f, false },
    { 163, 0.0f, 0.0f, 0.0f, false },
    { 286, 0.0f, 0.0f, 0.0f, false },
    { 166, 0.0f, 0.0f, 0.0f, false },
    { 165, 0.0f, 0.0f, 0.0f, false },
    { 286, 0.0f, 0.0f, 0.0f, false },
};
int Team::Receptionist() { return LOBBY_MEMBERS[0].handle; }

struct Route { bool up; float ax, aback, bx, bback; };
static const Route ROUTES[] = {
    { false,   0.0f, 10.5f,   0.0f, 10.5f }, // the receptionist
    { false, -19.0f,  4.0f,  -8.5f,  4.0f }, // evidence - admin
    { false,   9.0f,  9.0f,  15.0f,  9.0f }, // data - canteen
    { false,  -4.5f, 12.4f,   4.5f, 12.4f }, // across the lobby
    { true,  -15.0f,  4.0f, -12.5f,  4.0f }, // operations
    { true,   -9.0f, 12.0f,  -2.5f, 12.0f }, // briefing - balcony
    { true,    9.0f,  4.0f,  16.0f,  4.0f }, // training - communications
    { true,   15.0f,  1.4f,  19.0f,  1.4f }, // communications window
};
static bool s_Heading_[8] = {};
static bool s_Welcomed = false;

// Staff at their work: where (metres across, back from the glass), facing
// (relative to the building; 0 looks in from the glass) and what they do
struct Job { int model; float x, back; bool up; float heading; const char* anim; const char* ifp; bool sit; };
#define SIT_TYPE "OFF_Sit_Type_Loop", "INT_OFFICE", true
#define SIT_IDLE "SEAT_idle", "PED", true        // relaxed, hands resting
#define SIT_EAT "FF_Sit_Eat1", "FOOD", true
static const Job JOBS[] = {
    // canteen: the server behind the counter and people at the tables
    { 150,  20.55f,  4.5f,  false,  90.0f, "Barman_idle", "BAR", false },
    { 165,  15.55f,  2.9f,  false,   0.0f, SIT_EAT },
    { 163,  16.45f,  4.3f,  false, 180.0f, SIT_EAT },
    { 286,  15.55f,  6.9f,  false, 180.0f, SIT_EAT },
    { 164,  16.45f, 10.5f,  false,   0.0f, SIT_EAT },
    // administration, data and evidence
    { 163, -11.5f,  11.0f,  false, 180.0f, SIT_TYPE },
    { 164,  -8.0f,  11.0f,  false, 180.0f, SIT_TYPE },
    { 286, -11.5f,   7.8f,  false, 180.0f, SIT_TYPE },
    { 166,   9.15f, 11.0f,  false, 180.0f, SIT_TYPE },
    { 165,  11.35f, 11.0f,  false, 180.0f, SIT_TYPE },
    { 286, -15.65f, 11.0f,  false, 180.0f, SIT_TYPE },
    { 164, -15.9f,   5.4f,  false,  90.0f, "Coplook_think", "COP_AMBIENT", false },
    // operations
    { 165, -14.75f, 11.0f,  true,  180.0f, SIT_TYPE },
    { 286, -12.25f, 11.0f,  true,  180.0f, SIT_TYPE },
    { 166, -12.3f,   7.1f,  true,    0.0f, "Coplook_think", "COP_AMBIENT", false },
    // director's office: a visitor waiting
    { 163, -16.75f,  7.8f,  true,   90.0f, SIT_IDLE },
    // briefing: the speaker and those listening
    { 286,  -8.5f,  11.4f,  true,  180.0f, "Coplook_nod", "COP_AMBIENT", false },
    { 163, -10.17f,  5.0f,  true,    0.0f, SIT_IDLE },
    { 164,  -6.83f,  5.0f,  true,    0.0f, SIT_IDLE },
    { 165,  -9.33f,  7.0f,  true,    0.0f, SIT_IDLE },
    { 166,  -7.67f,  3.0f,  true,    0.0f, SIT_IDLE },
    // gym (the second one lifts, see Gym.cpp)
    { 285,   9.6f,   9.8f,  true,    0.0f, "GYMshadowbox", "GYMNASIUM", false },
    { 286,   8.4f,   8.6f,  true,   90.0f, "gym_free_A", "FREEWEIGHTS", false },
    // communications
    { 165,  15.35f, 11.0f,  true,  180.0f, SIT_TYPE },
    { 164,  19.15f, 11.0f,  true,  180.0f, SIT_TYPE },
    { 286,  15.35f,  7.8f,  true,  180.0f, SIT_TYPE },
};
static const int JOB_COUNT = sizeof(JOBS) / sizeof(JOBS[0]);
static const int LIFTER = 22;             // index of the weightlifter above
static const int AT_ONCE = 14;            // only the nearest are kept, for speed
static const float SHOW = 22.0f, HIDE = 27.0f;
static int s_Workers[JOB_COUNT] = {};
static int s_WorkTick = 0, s_AnimTick = 0;

static void Dismiss(int& handle)
{
    if (handle && CleoFunctions::CHAR_EXISTS(handle)) CleoFunctions::DELETE_CHAR(handle);
    handle = 0;
}

static void DismissWorkers()
{
    for (int& handle : s_Workers) Dismiss(handle);
}

int Team::Lifter() { return s_Workers[LIFTER]; }

static void Work(int dt, const CVector& player)
{
    const bool refresh = (s_AnimTick -= dt) <= 0; // start again anything that stopped
    if (refresh) s_AnimTick = 4000;
    if ((s_WorkTick -= dt) > 0 && !refresh) return;
    s_WorkTick = 300;

    float mx, my;
    Compound::Local(player.x, player.y, mx, my);
    const bool up = player.z - 1.0f - Compound::Floor() > Interior::UPSTAIRS * 0.6f;

    int count = 0, best = -1;
    float bestD = 1e9f;
    for (int i = 0; i < JOB_COUNT; ++i)
    {
        const Job& job = JOBS[i];
        float d = hypotf(mx - job.x, my - 30.0f - job.back);
        if (job.up != up) d += 6.0f;
        int& handle = s_Workers[i];
        if (handle && !CleoFunctions::CHAR_EXISTS(handle)) handle = 0;
        if (handle)
        {
            if (d > HIDE) Dismiss(handle);
            else
            {
                ++count;
                if (refresh && CleoFunctions::ANIMS_READY(job.ifp))
                {
                    if (!job.sit && job.anim[0] == 'C') // standing about: vary it
                    {
                        static const char* STAND[] = { "Coplook_watch", "Coplook_think", "Coplook_nod", "Coplook_shake", "Coplook_loop" };
                        CleoFunctions::PLAY_ANIM_FROM(handle, STAND[rand() % 5], "COP_AMBIENT", 3800);
                    }
                    else CleoFunctions::PLAY_ANIM_LOOP(handle, job.anim, job.ifp);
                }
            }
        }
        else if (d < SHOW && d < bestD) { bestD = d; best = i; }
    }
    if (best < 0 || count >= AT_ONCE) return; // one new person at a time

    const Job& job = JOBS[best];
    CleoFunctions::REQUEST_MODEL(job.model);
    const bool anims = CleoFunctions::ANIMS_READY(job.ifp);
    if (!CleoFunctions::HAS_MODEL_LOADED(job.model) || !anims) { s_WorkTick = 100; return; }
    float x, y;
    Compound::Spot(job.x, 30.0f + job.back, x, y);
    const int handle = CleoFunctions::CREATE_CHAR(4, job.model, x, y,
        Compound::Floor() + 0.06f + (job.up ? Interior::UPSTAIRS : 0.0f), Compound::Heading() + job.heading);
    s_Workers[best] = handle;
    CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(job.model);
    if (job.sit) CleoFunctions::SEAT(handle);
    else CleoFunctions::SET_CHAR_STAY(handle, true);
    CleoFunctions::PLAY_ANIM_LOOP(handle, job.anim, job.ifp);
}

static Site s_HQ = { 0.0f, 0.0f, 0.0f, HQ_MEMBERS, HQ_COUNT, false, 0 };
static Site s_Lobby = { 0.0f, 0.0f, 0.0f, LOBBY_MEMBERS, 8, false, 0 };
static Site s_Square = { 1479.0f, -1673.0f, 13.1f, SQUARE_MEMBERS, 6, false, 0 };

static const char* CHAT[5][2] = {
    { "Agent: Keep your eyes on the hands.",   "You: Understood." },
    { "Agent: Quiet shift. Let's keep it so.", "You: Stay sharp." },
    { "Agent: North side clear. Your sector?", "You: All clear." },
    { "Agent: First week? Trust your training.", "You: Thanks." },
    { "Agent: HQ coffee is still terrible.",   "You: I'll bring my own." },
};

static int s_Near = 0;          // agent close enough to talk to
static int s_TalkTime = 0;      // subtitles on screen
static int s_Line = 0;
static int s_Think = 0;         // until an agent picks something new to do
static int s_GreetWait = 20000; // until someone comes over to CJ
static int s_AmbientWait = 9000;
static int s_Greeter = 0, s_GreetTime = 0;
static int s_Pressing = 0;      // 1 TALK, 2 RADIO
static int s_CrowdWait = 0;     // until the next look for bystanders
static int s_MoveSay = 0;       // so the warnings do not pile up
static bool s_Cleared = false;  // street crowd is thinned

static bool Paused() { return (userPaused && *userPaused) || (codePaused && *codePaused); }
static int Rand(int from, int to) { return from + rand() % (to - from + 1); }

static float Distance(float ax, float ay, float bx, float by)
{
    return sqrtf((ax - bx) * (ax - bx) + (ay - by) * (ay - by));
}

struct Box { float x, y, w, h; };
static void Layout(Box& talk, Box& radio)
{
    float sx, sy;
    bool measured;
    Input::GetScaleInfo(sx, sy, measured);
    const float sw = ScreenGetWidth ? ScreenGetWidth() / sx : 1080.0f;
    const float sh = ScreenGetHeight ? ScreenGetHeight() / sy : 580.0f;
    talk = { sw * 0.5f - 85.0f, sh * 0.66f, 170.0f, 46.0f };
    radio = { sw * 0.5f - 62.0f, sh * 0.10f, 124.0f, 40.0f };
}
static bool In(const Box& b, float x, float y) { return x >= b.x && x <= b.x + b.w && y >= b.y && y <= b.y + b.h; }

static void Despawn(Site& s)
{
    for (int i = 0; i < s.count; ++i)
    {
        Member& m = s.members[i];
        if (m.handle && CleoFunctions::CHAR_EXISTS(m.handle)) CleoFunctions::DELETE_CHAR(m.handle);
        m.handle = 0;
    }
    s_Greeter = 0;
    if (&s == &s_Lobby) DismissWorkers();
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
        float z = s.z;
        // our own floors and yard are flat: asking for the ground could give a roof
        if (&s == &s_Lobby) z = m.receptionist ? s.z : Compound::Floor() + 0.06f + (ROUTES[i].up ? Interior::UPSTAIRS : 0.0f);
        else if (&s == &s_HQ) z = Compound::Floor();
        else
        {
            z = CleoFunctions::GROUND_Z(x, y, s.z + 2.0f);
            if (fabsf(z - s.z) > 4.0f) z = s.z;
        }
        m.handle = CleoFunctions::CREATE_CHAR(m.receptionist ? 5 : 4, m.model, x, y, z, m.heading);
        m.busy = Rand(1000, 6000);
        if (m.handle && s.area) CleoFunctions::SET_CHAR_AREA(m.handle, s.area);
        if (m.handle && m.receptionist) CleoFunctions::SEAT(m.handle); // in her chair
    }
    for (int i = 0; i < s.count; ++i)
        CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(s.members[i].model);
    s.spawned = true;
    Log::Info("Team: agents placed");
}

static bool Position(const Member& m, float& x, float& y, float& z)
{
    if (!m.handle || !CleoFunctions::CHAR_ALIVE(m.handle)) return false;
    CleoFunctions::GET_CHAR_COORDINATES(m.handle, &x, &y, &z);
    return true;
}

// Small things an agent does on their own
struct Act { const char* anim; const char* ifp; int ms; };
static const Act IDLES[] = {
    { "Coplook_watch",  "COP_AMBIENT", 5000 },
    { "Coplook_think",  "COP_AMBIENT", 4000 },
    { "Coplook_nod",    "COP_AMBIENT", 2500 },
    { "Coplook_shake",  "COP_AMBIENT", 2500 },
    { "Coplook_loop",   "COP_AMBIENT", 6000 },
    { "Copbrowse_loop", "COP_AMBIENT", 4000 },
    { "XPRESSscratch",  "PED",         3000 },
    { "IDLE_HBHB",      "PED",         3500 },
    { "phone_talk",     "PED",         4500 }, // checking in on the earpiece
};
static const char* TALKS[8] = { "prtial_gngtlkA", "prtial_gngtlkB", "prtial_gngtlkC", "prtial_gngtlkD",
                                "prtial_gngtlkE", "prtial_gngtlkF", "prtial_gngtlkG", "prtial_gngtlkH" };

static int s_Pair[2] = { 0, 0 }; // agents in a conversation
static int s_PairTime = 0, s_PairTurn = 0, s_PairBeat = 0;

// The two in a conversation take turns: one talks with his hands, one listens
static void Converse(int dt)
{
    if (s_PairTime <= 0) return;
    s_PairTime -= dt;
    if ((s_PairBeat -= dt) > 0) return;
    if (!CleoFunctions::CHAR_ALIVE(s_Pair[0]) || !CleoFunctions::CHAR_ALIVE(s_Pair[1])) { s_PairTime = 0; return; }
    const int speaker = s_Pair[s_PairTurn], listener = s_Pair[1 - s_PairTurn];
    CleoFunctions::PLAY_ANIM_FROM(speaker, TALKS[rand() % 8], "GANGS", 2800);
    if (rand() % 2) CleoFunctions::PLAY_ANIM_FROM(listener, rand() % 3 ? "Coplook_nod" : "Coplook_shake", "COP_AMBIENT", 2200);
    s_PairTurn = 1 - s_PairTurn;
    s_PairBeat = 3000;
}

// Each free agent strolls near their post, does something idle,
// or walks over to a colleague, shakes hands and talks
static void Behave(Site& s, int dt, const CVector& player)
{
    for (int i = 0; i < s.count; ++i)
        if (s.members[i].busy > 0) s.members[i].busy -= dt;

    Converse(dt);
    if (s_Think > 0) return;

    Member& m = s.members[Rand(0, s.count - 1)];
    float x, y, z;
    if (m.receptionist || m.busy > 0 || m.handle == s_Greeter || !Position(m, x, y, z)) return;
    if (s.members == HQ_MEMBERS && &m - s.members >= 6) return; // the strollers, see Stroll
    s_Think = 500;

    const int roll = rand() % 10;
    Member& other = s.members[Rand(0, s.count - 1)];
    float ox, oy, oz;
    const bool chat = roll < 4 && s_PairTime <= 0 && &other != &m && !other.receptionist && other.busy <= 0 &&
                      other.handle != s_Greeter && Position(other, ox, oy, oz) && Distance(x, y, ox, oy) < 14.0f;
    if (chat)
    {
        if (Distance(x, y, ox, oy) > 2.0f)
        {
            // walk up first; they talk once they are side by side
            CleoFunctions::WALK_TO(m.handle, ox + 1.1f, oy, oz);
            m.busy = 2500;
            return;
        }
        CleoFunctions::FACE_CHAR(m.handle, other.handle);
        CleoFunctions::FACE_CHAR(other.handle, m.handle);
        s_Pair[0] = m.handle; s_Pair[1] = other.handle;
        s_PairTurn = 0;
        s_PairTime = 12000;
        s_PairBeat = 900;
        if (rand() % 3 == 0) // greet each other first
        {
            CleoFunctions::PLAY_ANIM_FROM(m.handle, "hndshkaa", "GANGS", 2600);
            CleoFunctions::PLAY_ANIM_FROM(other.handle, "hndshkaa", "GANGS", 2600);
            s_PairBeat = 2800;
        }
        m.busy = other.busy = 13000;
        if (!Audio::Busy() && !Ops::WindowOpen() && Distance(player.x, player.y, x, y) < 18.0f)
        {
            const std::string n = std::to_string(Rand(1, 9));
            Audio::Say("banter" + n, m.handle);
            Audio::Say("answer" + n, other.handle);
        }
        return;
    }

    const float toCj = Distance(player.x, player.y, x, y);
    if (roll < 5 && toCj < 6.0f && Mod::m_IsAgent) // acknowledge CJ
    {
        CleoFunctions::SET_CHAR_HEADING(m.handle, atan2f(-(player.x - x), player.y - y) * 57.2958f);
        CleoFunctions::PLAY_ANIM_FROM(m.handle, "Coplook_nod", "COP_AMBIENT", 2200);
        m.busy = 4000;
        return;
    }
    if (roll < 7)
    {
        const Act& act = IDLES[rand() % (sizeof(IDLES) / sizeof(IDLES[0]))];
        CleoFunctions::PLAY_ANIM_FROM(m.handle, act.anim, act.ifp, act.ms);
        m.busy = act.ms + Rand(500, 2500);
        return;
    }

    // stroll to a point near the agent's own post
    const float reach = s.area ? 0.12f : 0.1f;
    const float tx = s.x + m.dx + Rand(-30, 30) * reach;
    const float ty = s.y + m.dy + Rand(-30, 30) * (s.area ? 0.04f : 0.1f);
    CleoFunctions::WALK_TO(m.handle, tx, ty, z);
    m.busy = Rand(4000, 8000);
}

// Four of the agents outside walk out through the gate, or across the drive, and back
static void Stroll(int dt)
{
    static int wait[4] = {};
    for (int k = 0; k < 4; ++k)
    {
        Member& m = s_HQ.members[6 + k];
        float x, y, z, tx, ty;
        if ((wait[k] -= dt) > 0 || m.handle == s_Greeter || !Position(m, x, y, z)) continue;
        const float* to = s_Out[k] ? HQ_STROLL[k] : HQ_POSTS[6 + k];
        Compound::World(to[0], to[1], tx, ty);
        if (Distance(x, y, tx, ty) < 1.5f) { s_Out[k] = !s_Out[k]; wait[k] = Rand(1000, 4000); continue; }
        CleoFunctions::WALK_TO(m.handle, tx, ty, z);
        wait[k] = 6500; // the walk order lasts seven seconds
    }
}

// Indoors the staff keep to their routes, stopping now and then
static void Patrol(int dt)
{
    for (int i = 1; i < s_Lobby.count; ++i)
    {
        Member& m = s_Lobby.members[i];
        float x, y, z;
        if ((m.busy -= dt) > 0 || m.handle == s_Greeter || !Position(m, x, y, z)) continue;
        if (rand() % 5 == 0)
        {
            const Act& act = IDLES[rand() % (sizeof(IDLES) / sizeof(IDLES[0]))];
            CleoFunctions::PLAY_ANIM_FROM(m.handle, act.anim, act.ifp, act.ms);
            m.busy = act.ms + 500;
            continue;
        }
        const Route& r = ROUTES[i];
        s_Heading_[i] = !s_Heading_[i];
        float tx, ty;
        Compound::Spot(s_Heading_[i] ? r.bx : r.ax, 30.0f + (s_Heading_[i] ? r.bback : r.aback), tx, ty);
        CleoFunctions::WALK_TO(m.handle, tx, ty, s_Lobby.z + (r.up ? Interior::UPSTAIRS : 0.0f) + 1.0f);
        m.busy = Rand(9000, 14000);
    }
}

// Bystanders who come too close are told to leave by CJ or the closest agent
static void ClearCrowd(Site& s, int dt, const CVector& player)
{
    if (s_MoveSay > 0) s_MoveSay -= dt;
    if ((s_CrowdWait -= dt) > 0) return;
    s_CrowdWait = 1200;

    for (int i = -1; i < s.count; ++i) // -1 is CJ
    {
        float x = player.x, y = player.y, z = player.z;
        if (i >= 0 && (s.members[i].receptionist || !Position(s.members[i], x, y, z))) continue;
        const int ped = CleoFunctions::CIVILIAN_NEAR(x, y, z, 6.0f);
        if (!ped || ped == Ops::Intruder()) continue;

        float px = 0, py = 0, pz = 0;
        CleoFunctions::GET_CHAR_COORDINATES(ped, &px, &py, &pz);
        float dx = px - s.x, dy = py - s.y;
        const float len = sqrtf(dx * dx + dy * dy);
        if (len < 0.5f) { dx = 1.0f; dy = 0.0f; } else { dx /= len; dy /= len; }
        CleoFunctions::WALK_TO(ped, px + dx * 18.0f, py + dy * 18.0f, pz);
        CleoFunctions::RELEASE_CHAR(ped);

        if (s_MoveSay <= 0 && !Audio::Busy() && !Ops::WindowOpen())
        {
            const std::string n = std::to_string(Rand(1, 3));
            if (i < 0) Audio::Say("cjmove" + n, Audio::PLAYER);
            else
            {
                Member& m = s.members[i];
                CleoFunctions::FACE_CHAR(m.handle, ped);
                m.busy = 4000;
                Audio::Say("move" + n, m.handle);
            }
            s_MoveSay = 7000;
        }
        return;
    }
}

static void Subtitle(int line)
{
    s_Line = line;
    s_TalkTime = 8000;
    const std::string n = std::to_string(line + 1);
    Audio::Say("chat" + n, s_Near ? s_Near : s_Greeter);
    Audio::Say("reply" + n, Audio::PLAYER);
}

// CJ talking to a member of the public
static int s_Civilian = 0;     // one standing close enough
static int s_Spoke = 0;        // the one being talked to
static int s_SpokeTime = 0;    // until they are free again

static void LetGo()
{
    if (s_Spoke) CleoFunctions::RELEASE_CHAR(s_Spoke);
    s_Spoke = 0;
}

static void FaceEachOther(int civilian, const CVector& player)
{
    float x = 0, y = 0, z = 0;
    CleoFunctions::GET_CHAR_COORDINATES(civilian, &x, &y, &z);
    CleoFunctions::SET_CHAR_HEADING(civilian, atan2f(-(player.x - x), player.y - y) * 57.2958f);
    CleoFunctions::SET_CHAR_HEADING(CleoFunctions::GET_PLAYER_ACTOR(0), atan2f(-(x - player.x), y - player.y) * 57.2958f);
}

static void ChatWith(int civilian, const CVector& player)
{
    LetGo();
    FaceEachOther(civilian, player);
    const bool male = CleoFunctions::CHAR_MALE(civilian);
    CleoFunctions::PLAY_ANIM(civilian, "IDLE_chat", 7000);
    Audio::Say("cjhi" + std::to_string(Rand(1, 3)), Audio::PLAYER);
    Audio::Say((male ? "civm" : "civf") + std::to_string(Rand(1, 3)), civilian);
    s_Spoke = civilian;
    s_SpokeTime = 8000;
}

static void SendAway(int civilian, const CVector& player)
{
    LetGo();
    FaceEachOther(civilian, player);
    const bool male = CleoFunctions::CHAR_MALE(civilian);
    Audio::Say("cjmove" + std::to_string(Rand(1, 3)), Audio::PLAYER);
    Audio::Say((male ? "okm" : "okf") + std::to_string(Rand(1, 2)), civilian);
    s_Spoke = civilian;
    s_SpokeTime = 2500; // then they walk off
}

static void UpdateCivilian(int dt, const CVector& player)
{
    if (s_Spoke && (s_SpokeTime -= dt) <= 0)
    {
        float x = 0, y = 0, z = 0;
        if (CleoFunctions::CHAR_ALIVE(s_Spoke))
        {
            CleoFunctions::GET_CHAR_COORDINATES(s_Spoke, &x, &y, &z);
            float dx = x - player.x, dy = y - player.y;
            const float len = sqrtf(dx * dx + dy * dy);
            if (len > 0.1f) CleoFunctions::WALK_TO(s_Spoke, x + dx / len * 16.0f, y + dy / len * 16.0f, z);
        }
        LetGo();
    }
}

void Team::Welcome(bool agent)
{
    int speaker = Audio::RADIO;
    float x, y, z;
    if (Position(LOBBY_MEMBERS[0], x, y, z))
    {
        speaker = LOBBY_MEMBERS[0].handle;
        const CVector p = CleoFunctions::GET_PLAYER_POSITION();
        CleoFunctions::SET_CHAR_HEADING(speaker, atan2f(-(p.x - x), p.y - y) * 57.2958f);
    }
    s_Welcomed = true;
    Audio::Say(agent ? "welcome" : "visitor", speaker);
}

// Brings the outdoor posts to wherever the headquarters stands
static void FollowCompound()
{
    static int revision = 0;
    if (revision == Compound::Revision()) return;
    revision = Compound::Revision();
    Despawn(s_HQ);
    Compound::World(0.0f, 24.0f, s_HQ.x, s_HQ.y);
    s_HQ.z = Compound::Floor() + 1.0f;
    for (int i = 0; i < s_HQ.count; ++i)
    {
        float x, y;
        Compound::World(HQ_POSTS[i][0], HQ_POSTS[i][1], x, y);
        HQ_MEMBERS[i].dx = x - s_HQ.x;
        HQ_MEMBERS[i].dy = y - s_HQ.y;
        HQ_MEMBERS[i].heading = Compound::Heading() + HQ_POSTS[i][2];
    }
}

void Team::Update(int dt)
{
    if (!Mod::m_HasCleoInitialized || Paused() || !CleoFunctions::PLAYER_DEFINED(0)) return;

    const CVector player = CleoFunctions::GET_PLAYER_POSITION();

    // Ready the talk animations before anyone needs them
    CleoFunctions::ANIMS_READY("COP_AMBIENT");
    CleoFunctions::ANIMS_READY("GANGS");

    FollowCompound();

    // Agents stand outside once you have joined; the desk inside is always staffed
    const float hq = Distance(player.x, player.y, s_HQ.x, s_HQ.y);
    if (s_HQ.spawned && (hq > 130.0f || !Mod::m_IsAgent || !Compound::Built())) Despawn(s_HQ);
    if (!s_HQ.spawned && Mod::m_IsAgent && Compound::Built() && hq < 100.0f) Spawn(s_HQ, true);

    // The building is staffed whenever CJ can see into it
    const bool inside = Interior::Inside();
    float bx, by;
    Compound::Spot(0.0f, 37.0f, bx, by);
    const float near = Distance(player.x, player.y, bx, by);
    if (s_Lobby.spawned && (near > 80.0f || !Compound::Built())) Despawn(s_Lobby);
    if (!s_Lobby.spawned && Compound::Built() && near < 62.0f)
    {
        float x, y, z, h;
        Interior::ReceptionistPoint(x, y, z, h);
        s_Lobby.x = x; s_Lobby.y = y; s_Lobby.z = z;
        for (int i = 0; i < s_Lobby.count; ++i)
        {
            float wx, wy;
            Compound::Spot(ROUTES[i].ax, 30.0f + ROUTES[i].aback, wx, wy);
            LOBBY_MEMBERS[i].dx = wx - x;
            LOBBY_MEMBERS[i].dy = wy - y;
            LOBBY_MEMBERS[i].heading = h;
        }
        Spawn(s_Lobby, true);
    }
    static bool wasInside = false;
    if (inside && !wasInside && s_Lobby.spawned) Team::Welcome(Mod::m_IsAgent);
    wasInside = inside;

    // The job site is staffed while you have the assignment
    const float sq = Distance(player.x, player.y, s_Square.x, s_Square.y);
    if (s_Square.spawned && (sq > 90.0f || (!Ops::OnSite() && sq > 45.0f))) Despawn(s_Square);
    if (!s_Square.spawned && Ops::OnSite() && sq < 80.0f) Spawn(s_Square, true);

    Site* site = inside && s_Lobby.spawned ? &s_Lobby
               : s_HQ.spawned && hq < 55.0f ? &s_HQ : (s_Square.spawned && sq < 60.0f ? &s_Square : nullptr);

    if (s_Think > 0) s_Think -= dt;
    if (s_TalkTime > 0) s_TalkTime -= dt;
    if (s_Lobby.spawned)
    {
        Patrol(dt);
        Work(dt, player);
        static int sit = 0, facing = 0;
        const int desk = s_Lobby.members[0].handle;
        if (facing > 0 && (facing -= dt) <= 0 && desk) CleoFunctions::SET_CHAR_HEADING(desk, Compound::Heading() + 180.0f);
        if (s_Welcomed) { facing = 7000; s_Welcomed = false; sit = 7000; }
        if ((sit -= dt) <= 0 && desk)
        {
            sit = 5000;
            CleoFunctions::ANIMS_READY("INT_OFFICE");
            CleoFunctions::PLAY_ANIM_LOOP(desk, rand() % 4 ? "OFF_Sit_Type_Loop" : "OFF_Sit_Idle_Loop", "INT_OFFICE");
            if (rand() % 4 == 0 && !Audio::Busy()) CleoFunctions::PLAY_UPPER_ANIM(desk, "phone_talk", 4500); // a call comes in
        }
    }
    if (s_HQ.spawned) Stroll(dt);
    if (site && site != &s_Lobby) Behave(*site, dt, player);
    if (site && site != &s_Lobby && Mod::m_IsAgent && !CleoFunctions::IS_PLAYER_IN_ANY_CAR(0)) ClearCrowd(*site, dt, player);

    // Fewer people walk the streets around an active job
    // also around the headquarters, which has people enough of its own
    const bool secure = (Ops::OnSite() && sq < 80.0f) || near < 70.0f;
    if (secure != s_Cleared)
    {
        CleoFunctions::SET_PED_DENSITY(secure ? 0.15f : 1.0f);
        s_Cleared = secure;
    }

    const bool onFoot = !CleoFunctions::IS_PLAYER_IN_ANY_CAR(0);
    const bool quiet = !Audio::Busy() && !Ops::WindowOpen() && !Menu::m_Visible;

    UpdateCivilian(dt, player);

    // Now and then an agent comes over to CJ, or dispatch calls one of them
    s_Near = 0;
    if (site && Mod::m_IsAgent)
    {
        for (int i = 0; i < site->count; ++i)
        {
            Member& m = site->members[i];
            float x, y, z;
            if (m.receptionist || !Position(m, x, y, z)) continue;
            const float d = Distance(player.x, player.y, x, y);
            if (onFoot && !s_Near && d < 2.5f && fabsf(player.z - z) < 2.0f) s_Near = m.handle;

            if (s_Greeter == m.handle)
            {
                s_GreetTime -= dt;
                if (d < 2.2f && quiet)
                {
                    CleoFunctions::SET_CHAR_HEADING(m.handle, atan2f(-(player.x - x), player.y - y) * 57.2958f);
                    if (rand() % 2)
                    {
                        CleoFunctions::PLAY_ANIM_FROM(m.handle, "hndshkaa", "GANGS", 2600);
                        CleoFunctions::PLAY_ANIM_FROM(CleoFunctions::GET_PLAYER_ACTOR(0), "hndshkaa", "GANGS", 2600);
                        Audio::Say("salute" + std::to_string(Rand(1, 3)), m.handle);
                    }
                    else Subtitle(Rand(0, 4));
                    m.busy = 7000;
                    s_Greeter = 0;
                }
                else if (s_GreetTime <= 0) s_Greeter = 0;
            }
        }

        if (s_GreetWait > 0) s_GreetWait -= dt;
        if (s_AmbientWait > 0) s_AmbientWait -= dt;
        Member& pick = site->members[Rand(0, site->count - 1)];
        float x, y, z;
        if (!pick.receptionist && quiet && Position(pick, x, y, z))
        {
            const float d = Distance(player.x, player.y, x, y);
            if (site != &s_Lobby && s_GreetWait <= 0 && onFoot && !s_Greeter && d > 2.5f && d < 12.0f)
            {
                s_Greeter = pick.handle;
                s_GreetTime = 6000;
                pick.busy = 6000;
                CleoFunctions::WALK_TO(pick.handle, player.x + (x - player.x) / d * 1.4f,
                                       player.y + (y - player.y) / d * 1.4f, player.z);
                s_GreetWait = Rand(20000, 40000);
            }
            else if (s_AmbientWait <= 0 && d < 25.0f && pick.busy <= 0)
            {
                const std::string n = std::to_string(Rand(1, 2));
                Audio::Say("radio" + n, pick.handle);
                Audio::Say("ack" + n, pick.handle);
                pick.busy = 8000;
                s_AmbientWait = Rand(20000, 40000);
            }
        }
    }

    // A member of the public within reach, when no colleague is
    s_Civilian = 0;
    if (onFoot && !inside && !s_Near && !s_Spoke)
    {
        const int ped = CleoFunctions::CIVILIAN_NEAR(player.x, player.y, player.z, 2.8f);
        if (ped && ped != Ops::Intruder()) s_Civilian = ped;
    }
    // hold on to the one the buttons are showing for, so it does not flicker
    static int shown = 0;
    static int hold = 0;
    if (s_Civilian) { shown = s_Civilian; hold = 700; }
    else if ((hold -= dt) <= 0 || s_Near || s_Spoke || !onFoot) shown = 0;
    s_Civilian = shown && CleoFunctions::CHAR_ALIVE(shown) ? shown : 0;

    // TALK, MOVE ALONG and RADIO buttons
    Box talk, radio, move;
    Layout(talk, radio);
    move = talk;
    if (s_Civilian && Mod::m_IsAgent) { talk.x -= 100.0f; move.x += 100.0f; }
    float tx, ty;
    Input::GetTouchMenu(tx, ty);
    const bool canTalk = (s_Near || s_Civilian) && s_TalkTime <= 0 && quiet;
    const bool canMove = s_Civilian && Mod::m_IsAgent && quiet;
    const bool canRadio = Mod::m_Enabled && onFoot && quiet;

    if (Input::IsTouchDown())
    {
        if (!s_Pressing && canTalk && In(talk, tx, ty)) s_Pressing = 1;
        if (!s_Pressing && canMove && In(move, tx, ty)) s_Pressing = 3;
        if (!s_Pressing && canRadio && In(radio, tx, ty)) s_Pressing = 2;
        return;
    }
    const int pressed = s_Pressing;
    s_Pressing = 0;
    if (pressed == 1 && canTalk && !s_Near && In(talk, tx, ty))
        ChatWith(s_Civilian, player);
    else if (pressed == 3 && canMove && In(move, tx, ty))
        SendAway(s_Civilian, player);
    else if (pressed == 1 && canTalk && In(talk, tx, ty))
    {
        float x = 0, y = 0, z = 0;
        CleoFunctions::GET_CHAR_COORDINATES(s_Near, &x, &y, &z);
        CleoFunctions::SET_CHAR_HEADING(s_Near, atan2f(-(player.x - x), player.y - y) * 57.2958f);
        for (Site* s : { &s_HQ, &s_Lobby, &s_Square })
            for (int i = 0; i < s->count; ++i)
                if (s->members[i].handle == s_Near) s->members[i].busy = 8000;
        Subtitle(Rand(0, 4));
    }
    else if (pressed == 2 && canRadio && In(radio, tx, ty))
    {
        Audio::Say("request", Audio::PLAYER);
        Audio::Say(Ops::HasAssignment() ? "statusjob" : "statusfree");
    }
}

bool Team::IsTouching() { return s_Pressing != 0; }

void Team::Draw()
{
    IMenuVSL* mv = reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
    if (!mv || Menu::m_Visible || Paused() || Ops::WindowOpen()) return;

    Box talk, radio;
    Layout(talk, radio);
    Box move = talk;
    if (s_Civilian && Mod::m_IsAgent) { talk.x -= 100.0f; move.x += 100.0f; }
    const CRGBA navy(8, 22, 60, 235), gold(255, 200, 40, 255), white(255, 255, 255, 255);
    mv->SetDrawWithFixedScale(true);

    auto button = [&](const Box& b, const char* label) {
        mv->DrawRect(CVector2D(b.x - 2, b.y - 2), CVector2D(b.w + 4, b.h + 4), gold);
        mv->DrawRect(CVector2D(b.x, b.y), CVector2D(b.w, b.h), navy);
        mv->DrawString(label, CVector2D(b.x + b.w * 0.5f, b.y + b.h * 0.24f), white, ALIGN_CENTER);
    };

    if (Mod::m_Enabled && !Audio::Busy()) button(radio, "~w~RADIO");

    if (s_TalkTime > 0)
    {
        mv->DrawRect(CVector2D(talk.x - 165, talk.y - 24), CVector2D(talk.w + 330, 70), navy);
        mv->DrawRect(CVector2D(talk.x - 165, talk.y - 24), CVector2D(talk.w + 330, 2), gold);
        mv->DrawString(CHAT[s_Line][0], CVector2D(talk.x + talk.w * 0.5f, talk.y - 16), white, ALIGN_CENTER);
        mv->DrawString(std::string("~y~") + CHAT[s_Line][1], CVector2D(talk.x + talk.w * 0.5f, talk.y + 14), gold, ALIGN_CENTER);
    }
    else if ((s_Near || s_Civilian) && !Audio::Busy())
    {
        button(talk, "~w~TALK");
        if (s_Civilian && Mod::m_IsAgent) button(move, "~w~MOVE ALONG");
    }
}

bool Team::AgentNear(float x, float y, float range, float level)
{
    for (const Site* s : { &s_HQ, &s_Lobby })
    {
        if (!s->spawned) continue;
        for (int i = 0; i < s->count; ++i)
        {
            float ax, ay, az;
            if (!s->members[i].receptionist && Position(s->members[i], ax, ay, az) && Distance(x, y, ax, ay) < range &&
                (level < -500.0f || fabsf(az - 1.0f - level) < 1.5f)) return true;
        }
    }
    return false;
}
