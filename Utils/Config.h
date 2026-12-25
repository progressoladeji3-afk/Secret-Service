#pragma once

#include <string>

class SSConfig
{
public:
    static void MakePaths();
    static void Load();
    static void Save();

    static std::string GetConfigFolder();

    // 3D HQ logo model ID (vanilla SA or custom installed DFF)
    // Default 1247 = star pickup. Set LogoModelId= in settings for custom.
    static int GetLogoModelId();

    // Draggable floating HUD logo position (screen space)
    static void GetFloatingLogoPos(float& x, float& y);
    static void SetFloatingLogoPos(float x, float y);

    // Draggable main menu panel (fixed-scale space) — returns true if saved values exist
    static bool GetPanelPos(float& x, float& y, float& w, float& h);
    static void SetPanelPos(float x, float y, float w, float h);
};
