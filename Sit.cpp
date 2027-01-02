#include "Sit.h"
#include "Utils/CleoFunctions.h"
#include "Utils/Log.h"

#include <mod/amlmod.h>

#include <cmath>
#include <string>

namespace
{
    struct V { float x, y, z; };
    void* (*s_GetPed)(int) = nullptr;
    void (*s_BonePosition)(void*, V*, unsigned int, bool) = nullptr;
    const unsigned int PELVIS = 2;
    const char* OFFICE = "OFF_Sit_Idle_Loop";

    enum Step { Start, MeasureOffice, MeasureRelaxed, Done, Office };
    struct Sitter { int handle; const char* anim; const char* ifp; Step step; int wait; V hips; };
    const int MOST = 16;
    Sitter s_Sitters[MOST] = {};

    // the hips, measured from the person's own position
    bool Hips(int handle, V& out)
    {
        void* ped = s_GetPed ? s_GetPed(handle) : nullptr;
        if (!ped || !s_BonePosition) return false;
        V bone = { 0, 0, 0 };
        s_BonePosition(ped, &bone, PELVIS, true);
        float x = 0, y = 0, z = 0;
        CleoFunctions::GET_CHAR_COORDINATES(handle, &x, &y, &z);
        out = { bone.x - x, bone.y - y, bone.z - z };
        return fabsf(out.x) < 1.5f && fabsf(out.y) < 1.5f && out.z > -1.4f && out.z < 0.4f;
    }

    void Run(Sitter& s, int dt)
    {
        if ((s.wait -= dt) > 0) return;
        switch (s.step)
        {
            case Start:
            {
                const bool office = CleoFunctions::ANIMS_READY("INT_OFFICE");
                if (!CleoFunctions::ANIMS_READY(s.ifp) || !office) { s.wait = 200; return; }
                CleoFunctions::PLAY_ANIM_LOOP(s.handle, OFFICE, "INT_OFFICE");
                s.step = s_GetPed && s_BonePosition ? MeasureOffice : Office;
                s.wait = 700;
                return;
            }
            case MeasureOffice:
                if (!Hips(s.handle, s.hips)) { s.step = Office; return; }
                CleoFunctions::PLAY_ANIM_LOOP(s.handle, s.anim, s.ifp);
                s.step = MeasureRelaxed;
                s.wait = 700;
                return;
            case MeasureRelaxed:
            {
                V now;
                if (!Hips(s.handle, now)) { s.step = Office; s.wait = 0; return; }
                const V move = { s.hips.x - now.x, s.hips.y - now.y, s.hips.z - now.z };
                float x = 0, y = 0, z = 0;
                CleoFunctions::GET_CHAR_COORDINATES(s.handle, &x, &y, &z);
                CleoFunctions::MOVE_CHAR(s.handle, x + move.x, y + move.y, z - 1.0f + move.z);
                CleoFunctions::PLAY_ANIM_LOOP(s.handle, s.anim, s.ifp);
                static int logged = 0;
                if (logged++ < 6)
                    Log::Info("Sit: " + std::string(s.anim) + " moved " + std::to_string(move.x) + " " +
                              std::to_string(move.y) + " " + std::to_string(move.z));
                s.step = Done;
                s.wait = 3000;
                return;
            }
            case Done:
                CleoFunctions::PLAY_ANIM_LOOP(s.handle, s.anim, s.ifp);
                s.wait = 3000;
                return;
            case Office: // could not measure: the pose that is known to fit the chairs
                CleoFunctions::PLAY_ANIM_LOOP(s.handle, OFFICE, "INT_OFFICE");
                s.wait = 3000;
                return;
        }
    }
}

void Sit::Install(void* hGTASA)
{
    s_GetPed = (void* (*)(int))aml->GetSym(hGTASA, "_ZN6CPools6GetPedEi");
    s_BonePosition = (void (*)(void*, V*, unsigned int, bool))aml->GetSym(hGTASA, "_ZN4CPed15GetBonePositionER5RwV3djb");
    Log::Info(std::string("Sit: measuring ") + (s_GetPed && s_BonePosition ? "ready" : "not available"));
}

void Sit::Relax(int handle, const char* anim, const char* ifp)
{
    if (!handle) return;
    Forget(handle);
    for (Sitter& s : s_Sitters)
        if (!s.handle) { s = { handle, anim, ifp, Start, 0, { 0, 0, 0 } }; return; }
}

void Sit::Forget(int handle)
{
    for (Sitter& s : s_Sitters)
        if (s.handle == handle) s.handle = 0;
}

void Sit::Update(int dt)
{
    for (Sitter& s : s_Sitters)
    {
        if (!s.handle) continue;
        if (!CleoFunctions::CHAR_ALIVE(s.handle)) { s.handle = 0; continue; }
        Run(s, dt);
    }
}
