#include "HqTextures.h"
#include "Utils/Config.h"
#include "Utils/Log.h"

#include <mod/amlmod.h>
#include "menuvsl/IMenuVSL.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <sys/stat.h>

extern void* g_menuVSL;

// puts assets/hq/tex/<name>.png into the library as <name>_begin .. <name>_end
#define SSQ_PICTURE(name)                                           \
    __asm__(".pushsection .rodata\n"                                \
            ".global " #name "_begin\n" ".hidden " #name "_begin\n" \
            #name "_begin:\n"                                       \
            ".incbin \"assets/hq/tex/" #name ".png\"\n"             \
            ".global " #name "_end\n" ".hidden " #name "_end\n"     \
            #name "_end:\n"                                         \
            ".popsection\n");                                       \
    extern "C" const unsigned char name##_begin[], name##_end[];

SSQ_PICTURE(ssq_panel)
SSQ_PICTURE(ssq_sign)
SSQ_PICTURE(ssq_stone)
SSQ_PICTURE(ssq_asphalt)
SSQ_PICTURE(ssq_pave)
SSQ_PICTURE(ssq_grass)
SSQ_PICTURE(ssq_leaf)
SSQ_PICTURE(ssq_bark)
SSQ_PICTURE(ssq_usflag)
SSQ_PICTURE(ssq_ssflag)
SSQ_PICTURE(ssq_window)
SSQ_PICTURE(ssq_doors)
SSQ_PICTURE(ssq_pilaster)
SSQ_PICTURE(ssq_granite)
SSQ_PICTURE(ssq_frond)
SSQ_PICTURE(ssq_shrub)
SSQ_PICTURE(ssq_lobby)
SSQ_PICTURE(ssq_marble)
SSQ_PICTURE(ssq_dmarble)
SSQ_PICTURE(ssq_wall)
SSQ_PICTURE(ssq_ceil)
SSQ_PICTURE(ssq_wood)
SSQ_PICTURE(ssq_leather)
SSQ_PICTURE(ssq_mat)
SSQ_PICTURE(ssq_logo)
SSQ_PICTURE(ssq_radar)
SSQ_PICTURE(ssq_screen)
SSQ_PICTURE(ssq_rack)
SSQ_PICTURE(ssq_glass)
SSQ_PICTURE(ssq_tint)
SSQ_PICTURE(ssq_vwall)
SSQ_PICTURE(ssq_maps)
SSQ_PICTURE(ssq_fridge)
SSQ_PICTURE(ssq_city)
SSQ_PICTURE(ssq_boards)
SSQ_PICTURE(ssq_t_hq)
SSQ_PICTURE(ssq_t_ops)
SSQ_PICTURE(ssq_t_brief)
SSQ_PICTURE(ssq_t_train)
SSQ_PICTURE(ssq_t_evid)
SSQ_PICTURE(ssq_t_data)
SSQ_PICTURE(ssq_t_cant)
SSQ_PICTURE(ssq_t_dir)
SSQ_PICTURE(ssq_t_comms)
SSQ_PICTURE(ssq_t_admin)

namespace
{
    struct Picture { const char* name; const unsigned char* begin; const unsigned char* end; void* texture; bool tried; };

#define SSQ_ENTRY(name) { #name, name##_begin, name##_end, nullptr, false }
    Picture s_Pictures[] = {
        SSQ_ENTRY(ssq_panel),
        SSQ_ENTRY(ssq_sign),
        SSQ_ENTRY(ssq_stone),
        SSQ_ENTRY(ssq_asphalt),
        SSQ_ENTRY(ssq_pave),
        SSQ_ENTRY(ssq_grass),
        SSQ_ENTRY(ssq_leaf),
        SSQ_ENTRY(ssq_bark),
        SSQ_ENTRY(ssq_usflag),
        SSQ_ENTRY(ssq_ssflag),
        SSQ_ENTRY(ssq_window),
        SSQ_ENTRY(ssq_doors),
        SSQ_ENTRY(ssq_pilaster),
        SSQ_ENTRY(ssq_granite),
        SSQ_ENTRY(ssq_frond),
        SSQ_ENTRY(ssq_shrub),
        SSQ_ENTRY(ssq_lobby),
        SSQ_ENTRY(ssq_marble),
        SSQ_ENTRY(ssq_dmarble),
        SSQ_ENTRY(ssq_wall),
        SSQ_ENTRY(ssq_ceil),
        SSQ_ENTRY(ssq_wood),
        SSQ_ENTRY(ssq_leather),
        SSQ_ENTRY(ssq_mat),
        SSQ_ENTRY(ssq_logo),
        SSQ_ENTRY(ssq_radar),
        SSQ_ENTRY(ssq_screen),
        SSQ_ENTRY(ssq_rack),
        SSQ_ENTRY(ssq_glass),
        SSQ_ENTRY(ssq_tint),
        SSQ_ENTRY(ssq_vwall),
        SSQ_ENTRY(ssq_maps),
        SSQ_ENTRY(ssq_fridge),
        SSQ_ENTRY(ssq_city),
        SSQ_ENTRY(ssq_boards),
        SSQ_ENTRY(ssq_t_hq),
        SSQ_ENTRY(ssq_t_ops),
        SSQ_ENTRY(ssq_t_brief),
        SSQ_ENTRY(ssq_t_train),
        SSQ_ENTRY(ssq_t_evid),
        SSQ_ENTRY(ssq_t_data),
        SSQ_ENTRY(ssq_t_cant),
        SSQ_ENTRY(ssq_t_dir),
        SSQ_ENTRY(ssq_t_comms),
        SSQ_ENTRY(ssq_t_admin),
    };

    void* Load(Picture& p)
    {
        IMenuVSL* menu = reinterpret_cast<IMenuVSL*>(g_menuVSL);
        if (!menu) return nullptr; // ask again next time
        p.tried = true;

        std::string folder = SSConfig::GetConfigFolder() + "/assets/";
        mkdir(folder.c_str(), 0777);
        const std::string path = folder + p.name + ".png";

        const size_t size = p.end - p.begin;
        if (FILE* f = fopen(path.c_str(), "wb")) // always fresh: the mod may have been updated
        {
            fwrite(p.begin, 1, size, f);
            fclose(f);
        }

        void* texture = menu->LoadRwTextureFromFile(path, p.name, true);
        if (!texture)
        {
            Log::Error(std::string("HqTextures: could not load ") + p.name);
            return nullptr;
        }
        uint8_t* t = (uint8_t*)texture;
        const size_t filter = 4 * sizeof(void*) + 64; // 0x50 on 32 bit
        *(uint32_t*)(t + filter) = 0x1102;             // smooth, repeating
        *(int*)(t + filter + 4) += 100000;             // the models never free it
        Log::Info(std::string("HqTextures: loaded ") + p.name);
        return texture;
    }
}

DECL_HOOK(void*, SsqTextureRead, const char* name, const char* mask)
{
    if (name && strncmp(name, "ssq_", 4) == 0)
        for (Picture& p : s_Pictures)
        {
            if (strcmp(name, p.name) != 0) continue;
            if (!p.texture && !p.tried) p.texture = Load(p);
            if (!p.texture) break;
            // each material that takes it holds one reference
            ++*(int*)((uint8_t*)p.texture + 4 * sizeof(void*) + 64 + 4);
            return p.texture;
        }
    return SsqTextureRead(name, mask);
}

// the police station radar icon becomes our badge: a normal place icon, which
// the big map knows how to list (the runway light used before is not)
static const int RADAR_SLOT = 30;
static void** s_RadarSprites = nullptr;

int HqTextures::RadarIcon()
{
    if (!s_RadarSprites) return 0;
    for (Picture& p : s_Pictures)
    {
        if (strcmp(p.name, "ssq_radar") != 0) continue;
        if (!p.texture && !p.tried) p.texture = Load(p);
        if (!p.texture) return 0;
        s_RadarSprites[RADAR_SLOT] = p.texture;
        return RADAR_SLOT;
    }
    return 0;
}

void HqTextures::Install(void* hGTASA)
{
    s_RadarSprites = (void**)aml->GetSym(hGTASA, "_ZN6CRadar16RadarBlipSpritesE");
    void* read = (void*)aml->GetSym(hGTASA, "_Z13RwTextureReadPKcS0_");
    if (!read)
    {
        Log::Error("HqTextures: missing symbol: texture read");
        return;
    }
    HOOK(SsqTextureRead, read);
    Log::Info("HqTextures: installed");
}
