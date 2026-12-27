#pragma once

// MenuVSL branding: logo texture, HQ world text, floating logo button.
// Requires MenuVSL installed.

struct CSprite2d; // from SimpleGTA via menuvsl

class Branding
{
public:
    static void Init();
    static void Update(int dt); // drag + tap on floating logo
    static bool HasMenuVSL();
    static void* GetMenuVSL(); // IMenuVSL*

    static void DrawHQWorldLogo();
    static void DrawFloatingLogo();
    static void TryLoadLogo();

    static bool IsHoldingLogo(); // a finger is on the floating logo
    static bool WasLogoTapped();
    static void UnlockFloatingLogo();
    static bool IsFloatingUnlocked();

    // For CustomUI header badge (may be null if not loaded)
    static CSprite2d* GetLogoSprite();
};
