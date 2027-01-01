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

    const int ENTITY_BYTES = 0x38; // buildings and dummy objects alike
    const int MATRIX_OFFSET = 0x14, FLAGS_OFFSET = 0x1C, MODEL_OFFSET = 0x22;
    const uint32_t USES_COLLISION = 1u << 0, IS_VISIBLE = 1u << 7;
    const int HQ_GROUNDS = 18631;

    // Everything the game places on the Probe'Inn lot (countn2 map stream)
    struct Old { int model; float x, y, z; };
    const Old OLD[] = {
        { 16146,  -97.23f, 1373.2f, 12.4f }, // the inn
        { 16778,  -79.94f, 1385.6f,  9.0f }, // saucer sign
        {  1468, -104.20f, 1376.5f, 10.5f }, // fences
        {  1468, -102.00f, 1364.4f, 10.5f },
        {  1468, -105.10f, 1366.5f, 10.5f },
        {  1493,  -89.90f, 1377.4f,  9.5f }, // door
    };

    Pool** s_Buildings = nullptr;
    Pool** s_Dummies = nullptr;
    void (*s_WorldRemove)(void*) = nullptr;
    uint8_t* s_Blips = nullptr;
    uint8_t* s_Spheres = nullptr;

    // the ground the headquarters stands on
    bool InsideLot(float x, float y) { return x > -140.0f && x < -81.0f && y > 1345.0f && y < 1413.0f; }

    // The game grows grass and scatters small plants over bare ground; not on ours
    void (*s_AddTriangle)(uintptr_t, const float*, const float*, const float*, uintptr_t, uintptr_t, uintptr_t, uintptr_t) = nullptr;
    void AddTriangle(uintptr_t self, const float* a, const float* b, const float* c,
                     uintptr_t surface, uintptr_t lighting, uintptr_t plants, uintptr_t objects)
    {
        if (a && InsideLot(a[0], a[1])) plants = objects = 0;
        s_AddTriangle(self, a, b, c, surface, lighting, plants, objects);
    }
    int (*s_ScatterObjects)(void*, const float*) = nullptr;
    int ScatterObjects(void* self, const float* triangle) // the triangle starts with its first corner
    {
        if (triangle && InsideLot(triangle[0], triangle[1])) return 0;
        return s_ScatterObjects(self, triangle);
    }

    // the swaying grass is not drawn while CJ is at the headquarters
    bool s_AtHQ = false;
    void (*s_DrawGrass)() = nullptr;
    void DrawGrass() { if (!s_AtHQ) s_DrawGrass(); }

    // small plants the game scatters are ordinary objects: hide those on our ground
    Pool** s_Objects = nullptr;
    uint8_t* (*s_GetObject)(int) = nullptr;
    int s_Reported = 0;
    void Report(const char* kind, int model, const float* p)
    {
        if (s_Reported >= 60 || (model >= 18600 && model <= 18700) || !InsideLot(p[0], p[1])) return;
        ++s_Reported;
        Log::Info(std::string("Site: on our ground: ") + kind + " model " + std::to_string(model) + " at " +
                  std::to_string((int)p[0]) + " " + std::to_string((int)p[1]) + " " + std::to_string((int)p[2]));
    }
    void HidePlants()
    {
        Pool* pool = s_Objects ? *s_Objects : nullptr;
        if (!pool || !s_GetObject || !pool->flags || pool->size <= 0 || pool->size > 5000) return;
        static bool listed = false;
        for (int i = 0; i < pool->size; ++i)
        {
            if (pool->flags[i] & 0x80) continue;
            uint8_t* entity = s_GetObject((i << 8) | pool->flags[i]);
            if (!entity) continue;
            const int model = *(uint16_t*)(entity + MODEL_OFFSET);
            uint8_t* matrix = *(uint8_t**)(entity + MATRIX_OFFSET);
            const float* p = (const float*)(matrix ? matrix + 0x30 : entity + 4);
            if (!listed) Report("object", model, p);
            if (model >= 615 && model <= 904 && InsideLot(p[0], p[1]))
                *(uint32_t*)(entity + FLAGS_OFFSET) &= ~(USES_COLLISION | IS_VISIBLE);
        }
        listed = true;
    }

    bool OnTheLot(int model, const float* p)
    {
        // trees, bushes, rocks and weeds
        if (model >= 615 && model <= 904 && InsideLot(p[0], p[1])) return true;
        for (const Old& old : OLD)
            if (model == old.model && fabsf(p[0] - old.x) < 2.0f && fabsf(p[1] - old.y) < 2.0f) return true;
        return false;
    }

    // Takes the old pieces out of the world. hqSeen: our grounds are in this pool
    int Clear(Pool** holder, bool remove, bool* hqSeen)
    {
        Pool* pool = holder ? *holder : nullptr;
        if (!pool || !pool->objects || !pool->flags || pool->size <= 0 || pool->size > 100000) return 0;

        int cleared = 0;
        for (int i = 0; i < pool->size; ++i)
        {
            if (pool->flags[i] & 0x80) continue; // empty slot
            uint8_t* entity = pool->objects + i * ENTITY_BYTES;
            const int model = *(uint16_t*)(entity + MODEL_OFFSET);
            if (model == HQ_GROUNDS && hqSeen) *hqSeen = true;
            if (!remove) continue;
            uint32_t& flags = *(uint32_t*)(entity + FLAGS_OFFSET);
            if (!(flags & (USES_COLLISION | IS_VISIBLE))) continue;
            uint8_t* matrix = *(uint8_t**)(entity + MATRIX_OFFSET);
            const float* position = (const float*)(matrix ? matrix + 0x30 : entity + 4);
            static int passes = 0;
            if (passes < 2) Report("map", model, position);
            if (i == pool->size - 1) ++passes;
            if (!OnTheLot(model, position)) continue;
            flags &= ~(USES_COLLISION | IS_VISIBLE);
            if (s_WorldRemove) s_WorldRemove(entity);
            ++cleared;
        }
        return cleared;
    }

    void ClearLot()
    {
        bool hq = false;
        Clear(s_Buildings, false, &hq);
        // keep the inn if the headquarters files are not installed
        if (!hq && !Compound::Built()) return;

        const int buildings = Clear(s_Buildings, true, nullptr);
        const int dummies = Clear(s_Dummies, true, nullptr);
        if (buildings || dummies)
            Log::Info("Site: cleared the lot, buildings " + std::to_string(buildings) +
                      ", objects " + std::to_string(dummies));

        // the game's own way of hiding map objects; it also covers ones already spawned
        static bool reported = false;
        for (const Old& old : OLD)
            CleoFunctions::HIDE_MAP_OBJECT(old.x, old.y, old.z, 2.0f, old.model);
        if (!reported)
        {
            reported = true;
            Log::Info("Site: old pieces hidden by script command");
        }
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
    s_Dummies = (Pool**)aml->GetSym(hGTASA, "_ZN6CPools13ms_pDummyPoolE");
    s_WorldRemove = (void (*)(void*))aml->GetSym(hGTASA, "_ZN6CWorld6RemoveEP7CEntity");
    void* add = (void*)aml->GetSym(hGTASA, "_ZN12CPlantLocTri3AddERK7CVectorS2_S2_h12tColLightingbb");
    if (add) aml->Hook(add, (void*)AddTriangle, (void**)&s_AddTriangle);
    void* scatter = (void*)aml->GetSym(hGTASA, "_ZN14CProcObjectMan20ProcessTriangleAddedEP12CPlantLocTri");
    if (scatter) aml->Hook(scatter, (void*)ScatterObjects, (void**)&s_ScatterObjects);
    Log::Info(std::string("Site: grass hook ") + (add ? "on" : "not found") + ", plants hook " + (scatter ? "on" : "not found"));
    void* grass = (void*)aml->GetSym(hGTASA, "_ZN9CPlantMgr6RenderEv");
    if (grass) aml->Hook(grass, (void*)DrawGrass, (void**)&s_DrawGrass);
    s_Objects = (Pool**)aml->GetSym(hGTASA, "_ZN6CPools14ms_pObjectPoolE");
    s_GetObject = (uint8_t* (*)(int))aml->GetSym(hGTASA, "_ZN6CPools9GetObjectEi");
    Log::Info(std::string("Site: grass drawing ") + (grass ? "hooked" : "not found") + ", object pool " +
              (s_Objects && s_GetObject ? "found" : "not found"));
    if (!s_Buildings) Log::Error("Site: missing symbol: building pool");
    if (!s_Dummies) Log::Error("Site: missing symbol: dummy pool");
    if (!s_WorldRemove) Log::Error("Site: missing symbol: world remove");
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
    s_AtHQ = fabsf(p.x + 105.0f) < 110.0f && fabsf(p.y - 1378.0f) < 110.0f;
    if (s_AtHQ) HidePlants();
    if (fabsf(p.x + 90.0f) < 250.0f && fabsf(p.y - 1378.0f) < 250.0f) ClearLot();
}
