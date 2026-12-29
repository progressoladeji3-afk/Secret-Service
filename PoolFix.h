#pragma once

// The beach headquarters adds collision models. With many map mods installed
// the game's collision model pool is already full, and it crashes while loading.
// This enlarges that pool right after the game creates it.
namespace PoolFix
{
    void Install(void* hGTASA);
}
