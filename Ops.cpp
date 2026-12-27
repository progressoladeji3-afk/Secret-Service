#include "Ops.h"
#include "Mod.h"
#include "AgentProfile.h"
#include "Menu/Menu.h"
#include "Utils/Audio.h"
#include "Utils/Branding.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Input.h"
#include "Utils/Log.h"

#include "menuvsl/IMenuVSL.h"

#include <cmath>

extern bool* userPaused;
extern bool* codePaused;
extern int (*ScreenGetWidth)();
extern int (*ScreenGetHeight)();

enum class Stage { Idle, Call, Confirm, EnRoute, Holding, Report };

static const float POST_X = 1479.0f, POST_Y = -1673.0f, POST_Z = 13.1f; // Pershing Square
static const int INTRUDER_MODEL = 29;

// Every patrol you complete makes the next one harder, with no last round
static int Round() { return AgentProfile::m_SuccessfulProtections + 1; }
static float Perimeter() { return Round() < 9 ? 37.0f - 2.0f * Round() : 20.0f; }
static int AwayLimit() { return Round() < 9 ? 16000 - 1000 * Round() : 7000; }
static int CallWait() { return Round() < 8 ? 43000 - 4000 * Round() : 15000; }

static int s_Intruder = 0, s_IntruderBlip = 0;
static int s_IntruderWalk = 0;  // until the walk order is renewed
static int s_NextIntruder = 0;
static int s_IntrudersLeft = 0;

static void RemoveIntruder(bool walkAway)
{
    if (s_IntruderBlip) CleoFunctions::DISABLE_MARKER(s_IntruderBlip);
    s_IntruderBlip = 0;
    if (s_Intruder && CleoFunctions::CHAR_EXISTS(s_Intruder))
    {
        if (walkAway)
        {
            float x = 0, y = 0, z = 0;
            CleoFunctions::GET_CHAR_COORDINATES(s_Intruder, &x, &y, &z);
            CleoFunctions::WALK_TO(s_Intruder, x + (x - POST_X) * 2.0f, y + (y - POST_Y) * 2.0f, z);
            CleoFunctions::RELEASE_CHAR(s_Intruder);
        }
        else CleoFunctions::DELETE_CHAR(s_Intruder);
    }
    s_Intruder = 0;
}

static Stage s_Stage = Stage::Idle;
static int s_Wait = 8000;       // until the next call
static int s_Hold = 0;          // time left on post
static int s_Away = 0;          // time spent too far from the post
static int s_Blip = 0, s_Sphere = 0;
static float s_Distance = 0.0f;

static bool s_Pressing = false;
static float s_PressX = 0, s_PressY = 0;

static bool Paused() { return (userPaused && *userPaused) || (codePaused && *codePaused); }

static bool DialogOpen() { return s_Stage == Stage::Call || s_Stage == Stage::Confirm || s_Stage == Stage::Report; }

struct Box { float x, y, w, h; };

// Window and its two reply buttons, centred in menu units
static void Layout(Box& win, Box& left, Box& right)
{
    float sx, sy;
    bool measured;
    Input::GetScaleInfo(sx, sy, measured);
    const float w = ScreenGetWidth ? ScreenGetWidth() / sx : 1080.0f;
    const float h = ScreenGetHeight ? ScreenGetHeight() / sy : 580.0f;
    win = { w * 0.5f - 270.0f, h * 0.54f, 540.0f, 176.0f };
    left = { win.x + 16, win.y + 122, 246, 40 };
    right = { win.x + 278, win.y + 122, 246, 40 };
}

static bool In(const Box& b, float x, float y)
{
    return x >= b.x && x <= b.x + b.w && y >= b.y && y <= b.y + b.h;
}

// Speaks the line, or beeps if the voice plugin is missing
static void Radio(const char* line)
{
    if (Audio::Ready()) Audio::Say(line);
    else CleoFunctions::PLAY_SOUND(1056);
}

static void SetStage(Stage s)
{
    s_Stage = s;
    s_Pressing = false;
}

static void ClearPost()
{
    RemoveIntruder(true);
    CleoFunctions::DISABLE_MARKER(s_Blip);
    CleoFunctions::DESTROY_SPHERE(s_Sphere);
    s_Blip = s_Sphere = 0;
}

static void Fail(const char* why)
{
    ClearPost();
    s_Stage = Stage::Idle;
    s_Wait = CallWait();
    AgentProfile::m_FailedProtections++;
    AgentProfile::AddReputation(-10);
    Menu::ShowNotification(std::string(why) + " Reputation -10.", 5000);
    Audio::Stop();
    Radio("failed");
}

static void Succeed()
{
    ClearPost();
    AgentProfile::m_SuccessfulProtections++;
    const AgentRank before = AgentProfile::m_Rank;
    AgentProfile::AddReputation(25);
    SetStage(Stage::Report);
    Radio("secure");
    if (AgentProfile::m_Rank != before)
    {
        Menu::ShowNotification("PROMOTED: " + AgentProfile::GetRankName(), 6000);
        Mod::WearSuit();
        Radio("promoted");
    }
}

static void Choose(bool left)
{
    if (s_Stage == Stage::Call)
    {
        if (left) // accept
        {
            AgentProfile::m_TotalAssignments++;
            AgentProfile::Save();
            SetStage(Stage::Confirm);
            Audio::Stop();
            Radio("accept");
            Radio("confirm");
        }
        else
        {
            s_Stage = Stage::Idle;
            s_Wait = 60000;
            Menu::ShowNotification("Dispatch: Understood. Assignment passed on.", 4000);
            Audio::Stop();
            Radio("decline");
            Radio("declined");
        }
    }
    else if (s_Stage == Stage::Confirm)
    {
        s_Blip = CleoFunctions::CREATE_MARKER_AT(POST_X, POST_Y, POST_Z, 0, 3);
        s_Sphere = CleoFunctions::CREATE_SPHERE(POST_X, POST_Y, POST_Z, 3.0f);
        s_Stage = Stage::EnRoute;
        Menu::ShowNotification(left ? "Agent: Roger that." : "Agent: Copy that.", 3000);
        Audio::Stop();
        Radio(left ? "roger" : "copy");
    }
    else if (s_Stage == Stage::Report)
    {
        s_Stage = Stage::Idle;
        s_Wait = CallWait();
        Menu::ShowNotification(left ? "Agent: Roger that." : "Agent: Copy that.", 3000);
        Radio(left ? "roger" : "copy");
    }
}

static void UpdateTouch()
{
    if (!DialogOpen() || Menu::m_Visible) { s_Pressing = false; return; }

    float x, y;
    Input::GetTouchMenu(x, y);
    Box win, left, right;
    Layout(win, left, right);

    if (Input::IsTouchDown())
    {
        if (!s_Pressing && In(win, x, y))
        {
            s_Pressing = true;
            s_PressX = x;
            s_PressY = y;
        }
    }
    else if (s_Pressing)
    {
        s_Pressing = false;
        if (In(left, s_PressX, s_PressY) && In(left, x, y)) Choose(true);
        else if (In(right, s_PressX, s_PressY) && In(right, x, y)) Choose(false);
    }
}

// A stranger walks toward the post; get to them before they get there
static void UpdateIntruder(int dt, const CVector& player)
{
    if (!s_Intruder)
    {
        if (s_IntrudersLeft <= 0 || (s_NextIntruder -= dt) > 0) return;
        CleoFunctions::REQUEST_MODEL(INTRUDER_MODEL);
        if (!CleoFunctions::HAS_MODEL_LOADED(INTRUDER_MODEL)) return;
        const float side = s_IntrudersLeft % 2 ? 1.0f : -1.0f;
        const float x = POST_X + side * 24.0f, y = POST_Y + side * 6.0f;
        float z = CleoFunctions::GROUND_Z(x, y, POST_Z + 2.0f);
        if (fabsf(z - POST_Z) > 4.0f) z = POST_Z;
        s_Intruder = CleoFunctions::CREATE_CHAR(4, INTRUDER_MODEL, x, y, z, 0.0f);
        CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(INTRUDER_MODEL);
        if (!s_Intruder) return;
        s_IntruderBlip = CleoFunctions::BLIP_FOR_CHAR(s_Intruder);
        s_IntruderWalk = 0;
        s_IntrudersLeft--;
        Menu::ShowNotification("Dispatch: Suspicious person! Intercept them.", 4000);
        Radio("intruder");
        return;
    }

    if (!CleoFunctions::CHAR_ALIVE(s_Intruder))
    {
        RemoveIntruder(true);
        s_NextIntruder = 8000;
        return;
    }
    float x = 0, y = 0, z = 0;
    CleoFunctions::GET_CHAR_COORDINATES(s_Intruder, &x, &y, &z);
    if ((s_IntruderWalk -= dt) <= 0)
    {
        CleoFunctions::WALK_TO(s_Intruder, POST_X, POST_Y, POST_Z);
        s_IntruderWalk = 5000;
    }
    const float toPlayer = sqrtf((x - player.x) * (x - player.x) + (y - player.y) * (y - player.y));
    const float toPost = sqrtf((x - POST_X) * (x - POST_X) + (y - POST_Y) * (y - POST_Y));
    if (toPlayer < 2.8f)
    {
        RemoveIntruder(true);
        s_NextIntruder = 8000;
        if (Audio::Ready()) Audio::Say("halt", Audio::PLAYER);
        Menu::ShowNotification("Intruder turned away.", 3000);
    }
    else if (toPost < 3.0f)
    {
        RemoveIntruder(true);
        s_NextIntruder = 8000;
        AgentProfile::AddReputation(-5);
        Menu::ShowNotification("Perimeter breached! Reputation -5.", 4000);
        Radio("breach");
    }
}

void Ops::Update(int dt)
{
    if (!Mod::m_HasCleoInitialized || !Mod::m_IsAgent || Paused()) return;

    const bool alive = CleoFunctions::PLAYER_DEFINED(0);
    const bool active = s_Stage == Stage::Confirm || s_Stage == Stage::EnRoute || s_Stage == Stage::Holding;

    if (!Mod::m_Enabled)
    {
        if (active) Fail("Assignment abandoned.");
        if (s_Stage == Stage::Call) Audio::Stop();
        s_Stage = Stage::Idle;
        s_Wait = 8000;
        return;
    }
    if (active && !alive) { Fail("Assignment failed."); return; }
    if (!alive) return;

    UpdateTouch();

    if (s_Stage == Stage::Idle)
    {
        if (!Menu::m_Visible && (s_Wait -= dt) <= 0)
        {
            SetStage(Stage::Call);
            Radio(AgentProfile::m_SuccessfulProtections == 0 ? "intro" : "call");
            Log::Info("Dispatch: assignment offered");
        }
        return;
    }
    if (s_Stage != Stage::EnRoute && s_Stage != Stage::Holding) return;

    const CVector pos = CleoFunctions::GET_PLAYER_POSITION();
    const float dx = pos.x - POST_X, dy = pos.y - POST_Y;
    s_Distance = sqrtf(dx * dx + dy * dy);

    if (s_Stage == Stage::EnRoute)
    {
        if (s_Distance < 5.0f && fabsf(pos.z - POST_Z) < 6.0f)
        {
            s_Stage = Stage::Holding;
            s_Hold = 60000;
            s_NextIntruder = 8000;
            s_IntrudersLeft = Round() - 1 < 3 ? Round() - 1 : 3;
            s_Away = 0;
            ClearPost(); // the marker goes; walk the area freely
            Menu::ShowNotification("Dispatch: Secure the area.", 3000);
            Radio("onsite");
        }
    }
    else if (s_Distance > Perimeter())
    {
        if (!s_Away)
        {
            Menu::ShowNotification("Dispatch: Return to the perimeter!", 4000);
            Radio("perimeter");
        }
        if ((s_Away += dt) > AwayLimit()) Fail("You left the area.");
    }
    else
    {
        s_Away = 0;
        UpdateIntruder(dt, pos);
        if ((s_Hold -= dt) <= 0) Succeed();
    }
}

int Ops::Intruder() { return s_Intruder; }
bool Ops::IsTouching() { return s_Pressing; }
bool Ops::WindowOpen() { return DialogOpen() && !Menu::m_Visible; }
bool Ops::OnSite() { return HasAssignment() || s_Stage == Stage::Report; }

bool Ops::HasAssignment() { return s_Stage == Stage::Confirm || s_Stage == Stage::EnRoute || s_Stage == Stage::Holding; }

const char* Ops::Objective() { return "Guard Pershing Square"; }

std::string Ops::Status()
{
    if (s_Stage == Stage::Holding) return s_Away ? "Get back to the area!" : "Round " + std::to_string(Round()) + " - " + std::to_string(s_Hold / 1000 + 1) + "s";
    if (s_Stage == Stage::EnRoute) return "En route " + std::to_string((int)s_Distance) + " m";
    return "Accepted";
}

void Ops::Draw()
{
    IMenuVSL* mv = reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
    if (!mv || Menu::m_Visible || Paused() || s_Stage == Stage::Idle) return;

    const CRGBA navy(8, 22, 60, 240), gold(255, 200, 40, 255), white(255, 255, 255, 255),
                green(30, 110, 60, 255), blue(40, 90, 180, 255), grey(50, 55, 75, 255);

    Box win, left, right;
    Layout(win, left, right);
    mv->SetDrawWithFixedScale(true);

    if (!DialogOpen())
    {
        const std::string text = std::string("~y~") + Objective() + "  ~w~" + Status();
        mv->DrawRect(CVector2D(win.x + 40, win.y + 140), CVector2D(win.w - 80, 34), navy);
        mv->DrawRect(CVector2D(win.x + 40, win.y + 140), CVector2D(win.w - 80, 2), gold);
        mv->DrawString(text, CVector2D(win.x + win.w * 0.5f, win.y + 146), white, ALIGN_CENTER);
        return;
    }

    mv->DrawRect(CVector2D(win.x - 3, win.y - 3), CVector2D(win.w + 6, win.h + 6), gold);
    mv->DrawRect(CVector2D(win.x, win.y), CVector2D(win.w, win.h), navy);
    mv->DrawString("~y~DISPATCH RADIO", CVector2D(win.x + 16, win.y + 10), gold, ALIGN_LEFT);
    mv->DrawRect(CVector2D(win.x + 12, win.y + 38), CVector2D(win.w - 24, 2), gold);

    const char* line1;
    const char* line2;
    const char* a;
    const char* b;
    if (s_Stage == Stage::Call)
    {
        const bool first = AgentProfile::m_SuccessfulProtections == 0;
        line1 = first ? "~w~Your first assignment, Agent." : "~w~Agent, report for duty.";
        line2 = "~w~Secure Pershing Square.";
        a = "~w~ACCEPT"; b = "~w~DECLINE";
    }
    else
    {
        line1 = s_Stage == Stage::Confirm ? "~w~Assignment confirmed." : "~w~Area secure. Good work, Agent.";
        line2 = s_Stage == Stage::Confirm ? "~w~Head to the red marker." : "~w~Reputation +25.";
        a = "~w~Roger that"; b = "~w~Copy that";
    }
    mv->DrawString(line1, CVector2D(win.x + 16, win.y + 52), white, ALIGN_LEFT);
    mv->DrawString(line2, CVector2D(win.x + 16, win.y + 82), white, ALIGN_LEFT);

    const bool call = s_Stage == Stage::Call;
    mv->DrawRect(CVector2D(left.x, left.y), CVector2D(left.w, left.h), call ? green : blue);
    mv->DrawRect(CVector2D(right.x, right.y), CVector2D(right.w, right.h), call ? grey : blue);
    mv->DrawString(a, CVector2D(left.x + left.w * 0.5f, left.y + 10), white, ALIGN_CENTER);
    mv->DrawString(b, CVector2D(right.x + right.w * 0.5f, right.y + 10), white, ALIGN_CENTER);
}
