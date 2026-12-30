#include "Site.h"
#include "Compound.h"
#include "Mod.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Log.h"

#include <mod/amlmod.h>

#include <cmath>
#include <cstdint>
#include <string>

namespace
{
    // the start of the game's CPool
    struct Pool { uint8_t* objects; uint8_t* flags; int size; };

    const int BUILDING_BYTES = 0x38;
    const int FLAGS_OFFSET = 0x1C, MODEL_OFFSET = 0x22;
    const uint32_t USES_COLLISION = 1u << 0, IS_VISIBLE = 1u << 7;
    const int INN = 16146, SAUCER_SIGN = 16778;

    Pool** s_Buildings = nullptr;
    uint8_t* s_Blips = nullptr;
    uint8_t* s_Spheres = nullptr;

    void HideInn()
    {
        Pool* pool = s_Buildings ? *s_Buildings : nullptr;
        if (!pool || !pool->objects || !pool->flags || pool->size <= 0 || pool->size > 100000) return;

        int hidden = 0;
        for (int i = 0; i < pool->size; ++i)
        {
            if (pool->flags[i] & 0x80) continue; // empty slot
            uint8_t* building = pool->objects + i * BUILDING_BYTES;
            const int model = *(uint16_t*)(building + MODEL_OFFSET);
            if (model != INN && model != SAUCER_SIGN) continue;
            uint32_t& flags = *(uint32_t*)(building + FLAGS_OFFSET);
            if (flags & (USES_COLLISION | IS_VISIBLE))
            {
                flags &= ~(USES_COLLISION | IS_VISIBLE);
                ++hidden;
            }
        }
        if (hidden) Log::Info("Site: hid " + std::to_string(hidden) + " inn buildings");
    }

    bool OldSite(const float* p)
    {
        return (fabsf(p[0] - 1481.0f) < 6.0f && fabsf(p[1] + 1771.0f) < 6.0f) || // City Hall
               (fabsf(p[0] - 350.0f) < 6.0f && fabsf(p[1] + 1845.2f) < 6.0f);    // beach
    }

    void RemoveOldMarkers()
    {
        if (s_Blips)
            for (int i = 0; i < 175; ++i)
            {
                uint8_t* blip = s_Blips + i * 0x28;
                if (!OldSite((float*)(blip + 8))) continue;
                const int counter = *(uint16_t*)(blip + 0x14);
                CleoFunctions::DISABLE_MARKER(i | (counter << 16));
                Log::Info("Site: removed an old map marker");
            }
        if (s_Spheres)
            for (int i = 0; i < 16; ++i)
            {
                uint8_t* sphere = s_Spheres + i * 0x18;
                if (!sphere[0] || !OldSite((float*)(sphere + 8))) continue;
                sphere[0] = 0;
                Log::Info("Site: removed an old marker sphere");
            }
    }
}

void Site::Install(void* hGTASA)
{
    s_Buildings = (Pool**)aml->GetSym(hGTASA, "_ZN6CPools16ms_pBuildingPoolE");
    s_Blips = (uint8_t*)aml->GetSym(hGTASA, "_ZN6CRadar13ms_RadarTraceE");
    s_Spheres = (uint8_t*)aml->GetSym(hGTASA, "_ZN11CTheScripts17ScriptSphereArrayE");
    if (!s_Buildings) Log::Error("Site: missing symbol: building pool");
    if (!s_Blips) Log::Error("Site: missing symbol: radar");
    if (!s_Spheres) Log::Error("Site: missing symbol: spheres");
}

void Site::Update(int dt)
{
    static int wait = 0, age = 0;
    static bool cleaned = false;
    if (!Mod::m_HasCleoInitialized || (wait += dt) < 300) return;
    age += wait;
    wait = 0;
    if (!CleoFunctions::PLAYER_DEFINED(0)) return;

    if (!cleaned && age > 3000)
    {
        cleaned = true;
        RemoveOldMarkers();
        CleoFunctions::DISABLE_ENTRY_EXIT(-88.59f, 1378.36f, 5.0f);
    }

    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    // keep the inn if the headquarters files are not installed
    if (Compound::Built() && fabsf(p.x + 90.0f) < 500.0f && fabsf(p.y - 1378.0f) < 500.0f) HideInn();
}
