#pragma once

// Optional MenuVSL branding: 3D HQ label + menu logo + full menu panel.
// When MenuVSL is not installed the mod still runs (SAADOX-safe);
// menu falls back to GXT / notification text only.

class Branding
{
public:
    static void Init();
    static void DrawHQWorldLogo();
    static void DrawMenuLogo();
    static void DrawMenuPanel();   // full item list when Menu is visible
    static bool HasMenuVSL();
};
