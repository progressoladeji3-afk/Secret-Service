#pragma once

// The headquarters models ask the game for textures named "ssq_...". The pictures
// are built into the mod and handed over when the game reads those models.
class HqTextures
{
public:
    static void Install(void* hGTASA);
    static int RadarIcon(); // sprite number showing our badge, 0 if unavailable
};
