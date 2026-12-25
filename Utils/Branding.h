#pragma once

// MenuVSL branding: logo texture, HQ world text, floating logo button.
// Requires MenuVSL installed.

class Branding
{
public:
    static void Init();
    static void Update(int dt); // drag + tap on floating logo
    static bool HasMenuVSL();
    static void* GetMenuVSL(); // IMenuVSL*

    static void DrawHQWorldLogo();
    static void DrawFloatingLogo(); // HUD button (replaces dry status / green zone)
    static void TryLoadLogo();      // safe deferred load

    static bool WasLogoTapped(); // true once after a short tap (not a drag)
};
