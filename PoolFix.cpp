#include "PoolFix.h"
#include "Utils/Log.h"

#include <mod/amlmod.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

namespace
{
    // the start of the game's CPool
    struct Pool
    {
        uint8_t* objects;
        uint8_t* flags;   // one per slot, 0x80 = free
        int      size;
        int      firstFree;
    };

    const int COL_MODEL_BYTES = 0x30;
    const int EXTRA_SLOTS = 6000;

    Pool** s_ColPool = nullptr;

    // Only safe while the pool is still empty: nothing points into it yet
    void Grow()
    {
        Pool* pool = s_ColPool ? *s_ColPool : nullptr;
        if (!pool || !pool->flags || pool->size < 1000 || pool->size > 60000)
        {
            Log::Error("PoolFix: collision pool not as expected, left alone");
            return;
        }
        for (int i = 0; i < pool->size; ++i)
            if (!(pool->flags[i] & 0x80))
            {
                Log::Error("PoolFix: collision pool already in use, left alone");
                return;
            }

        const int size = pool->size + EXTRA_SLOTS;
        uint8_t* objects = (uint8_t*)calloc(size, COL_MODEL_BYTES);
        uint8_t* flags = (uint8_t*)malloc(size);
        if (!objects || !flags)
        {
            free(objects);
            free(flags);
            Log::Error("PoolFix: not enough memory");
            return;
        }
        memset(flags, 0x80, size);
        Log::Info("PoolFix: collision models " + std::to_string(pool->size) + " -> " + std::to_string(size));
        // the old arrays are left allocated: the game's allocator owns them
        pool->objects = objects;
        pool->flags = flags;
        pool->size = size;
        pool->firstFree = -1;
    }
}

DECL_HOOK(void, PoolsInitialise)
{
    PoolsInitialise();
    Grow();
}

void PoolFix::Install(void* hGTASA)
{
    s_ColPool = (Pool**)aml->GetSym(hGTASA, "_ZN6CPools16ms_pColModelPoolE");
    void* init = (void*)aml->GetSym(hGTASA, "_ZN6CPools10InitialiseEv");
    if (!s_ColPool || !init)
    {
        Log::Error(std::string("PoolFix: missing symbol:") + (s_ColPool ? "" : " pool") + (init ? "" : " initialise"));
        return;
    }
    HOOK(PoolsInitialise, init);
    Log::Info("PoolFix: installed");
}
