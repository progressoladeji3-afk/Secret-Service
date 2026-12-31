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

void HqTextures::Install(void* hGTASA)
{
    void* read = (void*)aml->GetSym(hGTASA, "_Z13RwTextureReadPKcS0_");
    if (!read)
    {
        Log::Error("HqTextures: missing symbol: texture read");
        return;
    }
    HOOK(SsqTextureRead, read);
    Log::Info("HqTextures: installed");
}
