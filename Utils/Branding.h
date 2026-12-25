#pragma once

// MenuVSL branding: logo texture, HQ world text, status bar.
// Requires MenuVSL installed.

class Branding
{
public:
    static void Init();
    static bool HasMenuVSL();
    static void* GetMenuVSL(); // IMenuVSL*

    static void DrawHQWorldLogo();
    static void DrawStatusBar();
};
