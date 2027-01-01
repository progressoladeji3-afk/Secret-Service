#include "Interior.h"
#include "Compound.h"
#include "Mod.h"
#include "Menu/Menu.h"
#include "Utils/CleoFunctions.h"

#include <cmath>

static const int BADGE = 18651;
static const float FRONT = 30.0f, BACK = 44.0f, HALF = 21.0f; // the building
static const float DESK = 37.2f, BEHIND_DESK = 40.5f;

static int s_DeskSphere = 0, s_Badge = 0;
static float s_Turn = 0.0f;

void Interior::Init() {}

bool Interior::Inside()
{
    if (!CleoFunctions::PLAYER_DEFINED(0)) return false;
    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    float mx, my;
    Compound::Local(p.x, p.y, mx, my);
    const float up = p.z - Compound::Floor();
    return fabsf(mx) < HALF && my > FRONT && my < BACK && up > -1.0f && up < 8.4f;
}

void Interior::ReceptionPoint(float& x, float& y, float& z)
{
    Compound::Spot(0.0f, DESK, x, y);
    z = Compound::Floor() + 1.0f;
}

void Interior::ReceptionistPoint(float& x, float& y, float& z, float& heading)
{
    Compound::Spot(0.0f, BEHIND_DESK, x, y);
    z = Compound::Floor() + 0.5f; // on the dais
    heading = Compound::Heading() + 180.0f;
}

// Things CJ can use by walking up to them: metres across, metres back from the glass
enum Use { MEAL, ARMOUR, PUNCH, DESK_MENU, RADIO, NOTE };
struct Spot { float x, back; bool up; Use use; const char* text; bool inside; };
static Spot s_Spots[] = {
    {  19.0f,  5.0f, false, MEAL,      "Canteen: meal served, health restored.", false },
    {   9.75f, 4.0f, true,  ARMOUR,    "Training: body armour collected.", false },
    {  11.8f,  3.5f, true,  PUNCH,     "Training: working the bag.", false },
    {  11.8f,  7.7f, true,  PUNCH,     "Training: working the bag.", false },
    { -13.5f,  1.3f, true,  DESK_MENU, "Operations console.", false },
    {  -8.5f,  6.8f, true,  DESK_MENU, "Briefing seats.", false },
    {  17.25f, 8.0f, true,  RADIO,     "Communications: radio check. All posts reading loud and clear.", false },
    {   9.75f, 4.0f, false, NOTE,      "Data Center: systems secure. No intrusions found.", false },
    { -17.25f, 3.8f, false, NOTE,      "Evidence Room: chain of custody logged.", false },
    {  -9.75f, 4.5f, false, NOTE,      "Administrative Offices: your file is up to date.", false },
    { -18.5f,  4.4f, true,  NOTE,      "Director's Office: the Director expects your best, Agent.", false },
};

static void UseSpot(const Spot& s, int actor)
{
    if (!Mod::m_IsAgent)
    {
        Menu::ShowNotification("Agents only. Apply at reception first.", 3000);
        return;
    }
    Menu::ShowNotification(s.text, 4000);
    switch (s.use)
    {
        case MEAL:
            if (CleoFunctions::CHAR_HEALTH(actor) < 100) CleoFunctions::SET_CHAR_HEALTH(actor, 100);
            break;
        case ARMOUR: CleoFunctions::ADD_PLAYER_ARMOUR(0, 100); break;
        case PUNCH: CleoFunctions::PLAY_ANIM_FROM(actor, "gym_shadowbox", "GYMNASIUM", 4000); break;
        case RADIO: CleoFunctions::PLAY_SOUND(1052); break;
        case DESK_MENU: Menu::OpenMain(); break;
        case NOTE: break;
    }
}

static void Clear()
{
    if (s_DeskSphere) CleoFunctions::DESTROY_SPHERE(s_DeskSphere);
    if (s_Badge) CleoFunctions::DELETE_OBJECT(s_Badge);
    s_DeskSphere = s_Badge = 0;
}

// the reception marker: a ring on the floor with our badge turning above it
static void Marker(int dt)
{
    float x, y;
    Compound::Spot(0.0f, DESK, x, y);
    if (!s_DeskSphere) s_DeskSphere = CleoFunctions::CREATE_SPHERE(x, y, Compound::Floor(), 1.2f);
    if (s_Badge && !CleoFunctions::OBJECT_EXISTS(s_Badge)) s_Badge = 0;
    if (!s_Badge)
    {
        CleoFunctions::REQUEST_MODEL(BADGE);
        if (!CleoFunctions::HAS_MODEL_LOADED(BADGE)) return;
        s_Badge = CleoFunctions::CREATE_OBJECT_AT(BADGE, x, y, Compound::Floor() + 0.25f, 0.0f);
        CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(BADGE);
        return;
    }
    s_Turn = fmodf(s_Turn + 0.09f * (dt > 100 ? 100 : dt), 360.0f);
    CleoFunctions::SET_OBJECT_HEADING(s_Badge, s_Turn);
}

void Interior::Update(int dt)
{
    if (!Mod::m_HasCleoInitialized || !CleoFunctions::PLAYER_DEFINED(0)) return;

    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    float mx, my;
    Compound::Local(p.x, p.y, mx, my);

    // the marker is there whenever CJ is close enough to see the reception
    if (Compound::Built() && fabsf(mx) < 45.0f && my > -10.0f && my < 75.0f) Marker(dt);
    else Clear();

    if (!Inside()) return;
    CleoFunctions::ANIMS_READY("GYMNASIUM");
    const float height = p.z - 1.0f - Compound::Floor();
    for (Spot& s : s_Spots)
    {
        const float dx = mx - s.x, dy = my - (FRONT + s.back);
        const bool near = dx * dx + dy * dy < 1.2f * 1.2f && fabsf(height - (s.up ? UPSTAIRS : 0.0f)) < 1.5f;
        if (near && !s.inside && !Menu::m_Visible) UseSpot(s, CleoFunctions::GET_PLAYER_ACTOR(0));
        s.inside = near;
    }
}
