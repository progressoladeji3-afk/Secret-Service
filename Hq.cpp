#include "Hq.h"
#include "Mod.h"
#include "Menu/Menu.h"
#include "Utils/Branding.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Config.h"
#include "Utils/Input.h"
#include "Utils/Log.h"

#include "menuvsl/IMenuVSL.h"

#include <cmath>
#include <cstdio>
#include <string>

extern bool* userPaused;
extern bool* codePaused;
bool (*CalcScreenCoors)(const CVector& in, CVector* out, float* w, float* h, bool farClip, bool nearClip) = nullptr;

enum Kind { CAR, FLAG, EMBLEM, BANNER };
struct Item { const char* name; Kind kind; float x, y, z, heading; int handle; };

static const int CAR_MODEL = 599;    // copcarru
static const int FLAG_MODEL = 2614;  // US flag

static Item s_Items[] = {
    { "Car 1",        CAR,    1470.0f, -1746.0f, 13.6f, 270.0f },
    { "Car 2",        CAR,    1481.0f, -1746.0f, 13.6f, 270.0f },
    { "Car 3",        CAR,    1492.0f, -1746.0f, 13.6f, 270.0f },
    { "US flag left",  FLAG,  1473.0f, -1764.0f, 19.5f, 90.0f },
    { "US flag right", FLAG,  1489.0f, -1764.0f, 19.5f, 90.0f },
    { "Emblem",       EMBLEM, 1481.0f, -1767.0f, 24.0f, 0.0f },
    { "Service flag", BANNER, 1485.0f, -1765.0f, 21.0f, 0.0f },
};
static const int COUNT = sizeof(s_Items) / sizeof(s_Items[0]);
static int s_Next = 0;

static std::string File() { return SSConfig::GetConfigFolder() + "/hq_layout.ini"; }

static void Save()
{
    if (FILE* f = fopen(File().c_str(), "w"))
    {
        for (int i = 0; i < COUNT; ++i)
            fprintf(f, "%d %f %f %f %f\n", i, s_Items[i].x, s_Items[i].y, s_Items[i].z, s_Items[i].heading);
        fclose(f);
    }
}

void Hq::Init()
{
    if (FILE* f = fopen(File().c_str(), "r"))
    {
        int i;
        float x, y, z, h;
        while (fscanf(f, "%d %f %f %f %f", &i, &x, &y, &z, &h) == 5)
            if (i >= 0 && i < COUNT)
            {
                s_Items[i].x = x; s_Items[i].y = y; s_Items[i].z = z; s_Items[i].heading = h;
            }
        fclose(f);
    }
}

// Cars are only ever released, never deleted, while CJ could be sitting in one
static void Remove(Item& it)
{
    if (!it.handle) return;
    if (it.kind == CAR && CleoFunctions::CAR_EXISTS(it.handle)) CleoFunctions::RELEASE_CAR(it.handle);
    if (it.kind == FLAG && CleoFunctions::OBJECT_EXISTS(it.handle)) CleoFunctions::DELETE_OBJECT(it.handle);
    it.handle = 0;
}

void Hq::PlaceNext()
{
    if (CleoFunctions::IS_PLAYER_IN_ANY_CAR(0))
    {
        Menu::ShowNotification("Get out of the car first.", 3000);
        return;
    }
    Item& it = s_Items[s_Next];
    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    if (it.kind == CAR) { CleoFunctions::DELETE_CAR(it.handle); it.handle = 0; }
    else Remove(it);
    it.x = p.x; it.y = p.y;
    it.z = it.kind == EMBLEM ? p.z + 5.0f : it.kind == BANNER ? p.z + 2.5f : it.kind == FLAG ? p.z + 2.0f : p.z - 1.0f;
    it.heading = CleoFunctions::GET_PLAYER_HEADING(0);
    Save();
    Menu::ShowNotification(std::string(it.name) + " placed here. Step away to see it.", 4000);
    s_Next = (s_Next + 1) % COUNT;
}

void Hq::Update(int dt)
{
    static int wait = 0;
    if (!Mod::m_HasCleoInitialized || (wait += dt) < 500 || !CleoFunctions::PLAYER_DEFINED(0)) return;
    wait = 0;

    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    for (Item& it : s_Items)
    {
        if (it.kind != CAR && it.kind != FLAG) continue;
        const float d = sqrtf((p.x - it.x) * (p.x - it.x) + (p.y - it.y) * (p.y - it.y));
        if (d > 160.0f) { Remove(it); continue; }

        const bool exists = it.handle && (it.kind == CAR ? CleoFunctions::CAR_EXISTS(it.handle)
                                                         : CleoFunctions::OBJECT_EXISTS(it.handle));
        if (exists || d > 80.0f || d < 5.0f) continue; // never drop one on top of CJ

        const int model = it.kind == CAR ? CAR_MODEL : FLAG_MODEL;
        CleoFunctions::REQUEST_MODEL(model);
        if (!CleoFunctions::HAS_MODEL_LOADED(model)) continue;
        if (it.kind == CAR)
            it.handle = CleoFunctions::CREATE_PARKED_CAR(model, it.x, it.y, it.z, it.heading);
        else
        {
            it.handle = CleoFunctions::CREATE_OBJECT(model, it.x, it.y, it.z);
            CleoFunctions::SET_OBJECT_HEADING(it.handle, it.heading);
        }
        CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(model);
    }
}

void Hq::Draw()
{
    IMenuVSL* mv = reinterpret_cast<IMenuVSL*>(Branding::GetMenuVSL());
    CSprite2d* logo = Branding::GetLogoSprite();
    if (!mv || !logo || !logo->m_pTexture || !CalcScreenCoors || !Mod::m_HasCleoInitialized) return;
    if (Menu::m_Visible || (userPaused && *userPaused) || (codePaused && *codePaused)) return;

    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    float sx, sy;
    bool measured;
    Input::GetScaleInfo(sx, sy, measured);
    mv->SetDrawWithFixedScale(true);

    for (const Item& it : s_Items)
    {
        if (it.kind != EMBLEM && it.kind != BANNER) continue;
        const float d = sqrtf((p.x - it.x) * (p.x - it.x) + (p.y - it.y) * (p.y - it.y));
        if (d > 45.0f) continue;

        CVector world = { it.x, it.y, it.z }, screen;
        float w = 0, h = 0;
        if (!CalcScreenCoors(world, &screen, &w, &h, true, true)) continue;

        float size = h * (it.kind == EMBLEM ? 2.2f : 1.0f); // metres to pixels
        if (size > 260.0f) size = 260.0f;
        const float s = size / sy;
        const float cx = screen.x / sx, cy = screen.y / sy;
        if (it.kind == BANNER)
        {
            mv->DrawRect(CVector2D(cx - s * 0.8f, cy - s * 0.55f), CVector2D(s * 1.6f, s * 1.1f), CRGBA(255, 200, 40, 255));
            mv->DrawRect(CVector2D(cx - s * 0.76f, cy - s * 0.51f), CVector2D(s * 1.52f, s * 1.02f), CRGBA(8, 22, 60, 255));
        }
        mv->DrawSprite(logo, CVector2D(cx - s * 0.5f, cy - s * 0.5f), CVector2D(s, s));
    }
}
