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
static const float PERIMETER = 35.0f;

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
    CleoFunctions::DISABLE_MARKER(s_Blip);
    CleoFunctions::DESTROY_SPHERE(s_Sphere);
    s_Blip = s_Sphere = 0;
}

static void Fail(const char* why)
{
    ClearPost();
    s_Stage = Stage::Idle;
    s_Wait = 60000;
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
        s_Wait = 60000;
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
            s_Hold = 90000;
            s_Away = 0;
            ClearPost(); // the marker goes; walk the area freely
            Menu::ShowNotification("Dispatch: Secure the area.", 3000);
            Radio("onsite");
        }
    }
    else if (s_Distance > PERIMETER)
    {
        if (!s_Away)
        {
            Menu::ShowNotification("Dispatch: Return to the perimeter!", 4000);
            Radio("perimeter");
        }
        if ((s_Away += dt) > 15000) Fail("You left the area.");
    }
    else
    {
        s_Away = 0;
        if ((s_Hold -= dt) <= 0) Succeed();
    }
}

bool Ops::IsTouching() { return s_Pressing; }
bool Ops::WindowOpen() { return DialogOpen() && !Menu::m_Visible; }
bool Ops::OnSite() { return HasAssignment() || s_Stage == Stage::Report; }

bool Ops::HasAssignment() { return s_Stage == Stage::Confirm || s_Stage == Stage::EnRoute || s_Stage == Stage::Holding; }

const char* Ops::Objective() { return "Guard Pershing Square"; }

std::string Ops::Status()
{
    if (s_Stage == Stage::Holding) return s_Away ? "Get back to the area!" : "Patrol " + std::to_string(s_Hold / 1000 + 1) + "s";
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
