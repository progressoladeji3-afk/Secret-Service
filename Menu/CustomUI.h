#pragma once

// Custom-drawn Secret Service UI (mockup style).
// Uses MenuVSL DrawRect / DrawString / DrawSprite — not IWindow.

class CustomUI
{
public:
    static void Init();
    static void Update(int dt);
    static void Draw();
    static void HideTouchButtons(); // when the menu is closed

    static void TryLoadExtraTextures(); // agent.png, mission.png (safe, deferred)
};
