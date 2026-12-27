#include "Kit.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Log.h"

#include <string>

struct Cloth { const char* texture; const char* model; };
struct Gun { int weapon; int model; int ammo; };
struct KitDef
{
    const char* name;
    const char* guns;
    Cloth torso, legs, shoes;
    int armour;
    Gun gun[2];
};

#define BLACK_TR   { "suit1trblk", "suit1tr" }
#define DRESS_SHOE { "shoedressblk", "shoe" }
#define BOOTS      { "timberhike", "bask1" }

// The uniform textures replace CJ's suit colours. The modded player.img also rebuilds
// two unused torso models: "hawaii" = tucked shirt with belt, "vest" = the same plus armour
static const KitDef KITS[8] = {
    { "Black suit and tie",  "Silenced pistol",       { "suit1blk", "suit1" },    BLACK_TR, DRESS_SHOE,   0, { {23, 347, 120}, {0, 0, 0} } },
    { "White shirt and tie", "Silenced pistol",       { "suit1yellow", "hawaii" }, BLACK_TR, DRESS_SHOE,  50, { {23, 347, 150}, {0, 0, 0} } },
    { "Shirt and vest",      "Silenced pistol + MP5", { "suit1gang", "vest" },   BLACK_TR, BOOTS,      100, { {23, 347, 150}, {29, 353, 240} } },
    { "Counter Assault",     "Desert Eagle + M4",     { "suit1red", "vest" },    BLACK_TR, BOOTS,      100, { {24, 348, 56}, {31, 356, 300} } },
    { "Service jacket",      "Desert Eagle + MP5",    { "suit1blue", "suit1" },   BLACK_TR, DRESS_SHOE, 100, { {24, 348, 63}, {29, 353, 240} } },
    { "Black overcoat",      "Desert Eagle + M4",     { "suit1grey", "suit1" },   BLACK_TR, DRESS_SHOE, 100, { {24, 348, 70}, {31, 356, 300} } },
    { "Director overcoat",   "Silenced pistol",       { "suit1grey", "suit1" },   BLACK_TR, DRESS_SHOE, 100, { {23, 347, 170}, {0, 0, 0} } },
    { "Director General",    "Desert Eagle",          { "tuxedo", "suit2" },      BLACK_TR, DRESS_SHOE, 100, { {24, 348, 100}, {0, 0, 0} } },
};

static int Clamp(int i) { return i < 0 ? 0 : (i > 7 ? 7 : i); }
static int s_Pending = -1;

const char* Kit::Name(int i) { return KITS[Clamp(i)].name; }
const char* Kit::Guns(int i) { return KITS[Clamp(i)].guns; }

void Kit::Wear(int rankIndex)
{
    const KitDef& k = KITS[Clamp(rankIndex)];
    CleoFunctions::WEAR_OUTFIT(0, k.torso.texture, k.torso.model, k.legs.texture, k.legs.model,
                               k.shoes.texture, k.shoes.model);
    if (k.armour > 0) CleoFunctions::ADD_PLAYER_ARMOUR(0, k.armour);
    for (const Gun& g : k.gun)
        if (g.weapon) CleoFunctions::REQUEST_MODEL(g.model);
    s_Pending = Clamp(rankIndex);
    Log::Info(std::string("Kit: ") + k.name);
}

void Kit::Update()
{
    if (s_Pending < 0) return;
    const KitDef& k = KITS[s_Pending];
    for (const Gun& g : k.gun)
        if (g.weapon && !CleoFunctions::HAS_MODEL_LOADED(g.model)) return;
    for (const Gun& g : k.gun)
    {
        if (!g.weapon) continue;
        CleoFunctions::GIVE_PLAYER_WEAPON(0, g.weapon, g.ammo);
        CleoFunctions::MARK_MODEL_AS_NO_LONGER_NEEDED(g.model);
    }
    s_Pending = -1;
    Log::Info("Kit: weapons issued");
}
