#pragma once
// Minimal MenuVSL interface subset used by Secret Service (Danilo1301 pattern)
#include <string>
#include <functional>

struct CVector {
    float x = 0, y = 0, z = 0;
    CVector() = default;
    CVector(float x, float y, float z) : x(x), y(y), z(z) {}
};

struct CVector2D {
    float x = 0, y = 0;
    CVector2D() = default;
    CVector2D(float x, float y) : x(x), y(y) {}
};

struct CRGBA {
    unsigned char r = 0, g = 0, b = 0, a = 255;
    CRGBA() = default;
    CRGBA(unsigned char r, unsigned char g, unsigned char b) : r(r), g(g), b(b), a(255) {}
    CRGBA(unsigned char r, unsigned char g, unsigned char b, unsigned char a) : r(r), g(g), b(b), a(a) {}
};

enum eFontAlignment : unsigned char {
    ALIGN_CENTER = 0,
    ALIGN_LEFT = 1,
    ALIGN_RIGHT = 2
};

struct CSprite2d {
    struct RwTexture* m_pTexture;
};

// Only the methods we call — must match IMenuVSL layout for the first methods we use via virtual.
// Safer approach: we only call through methods that exist from 1.2.0+ and use the real interface pointer.
class IMenuVSL {
public:
    void* debug = nullptr;
    unsigned int deltaTime = 0;

    // We do not call early virtuals; we use a thin wrapper that only invokes known methods
    // via the real MenuVSL instance. For ABI safety we re-declare the full virtual set
    // matching Danilo's IMenuVSL.h order up to DrawWorldText.

    virtual void* AddWindow() = 0;
    virtual void* GetWindows() = 0; // actual returns vector — not used

    virtual void DrawRect(void* rect, CRGBA color) = 0; // CRect — not used directly
    virtual void DrawRect(CVector2D position, CVector2D size, CRGBA color) = 0;
    virtual void DrawString(std::string text, CVector2D position, CRGBA color, eFontAlignment align) = 0;
    virtual void DrawRectWithString(std::string text, CVector2D pos, CVector2D boxSize, CRGBA boxColor, CRGBA textColor, eFontAlignment align) = 0;

    virtual void DrawSprite(CSprite2d* sprite, CVector2D pos, CVector2D size) = 0;
    virtual void* LoadRwTextureFromFile(std::string file, std::string textureName, bool flipHorizontal = false) = 0;

    virtual void* AddWindowOptionsString(std::string, void*, std::string*, void*) = 0;
    virtual void* AddWindowMultiOptionsString(std::string, void*, void*, void*) = 0;
    virtual void* AddColorWindow(void*, CRGBA*, std::function<void()>) = 0;

    virtual void SetGlobalIntVariable(std::string key, int value) = 0;
    virtual int GetGlobalIntVariable(std::string key) = 0;

    virtual CVector2D ConvertWorldPositionToScreenPosition(CVector worldPosition) = 0;
    virtual void DrawWorldText(std::string text, CVector position, CRGBA color, eFontAlignment align) = 0;
    virtual void AddOnRender(std::function<void()> fn) = 0;
    virtual void SetFontScale(float sx, float sy) = 0;
    virtual CVector2D GetFontScale() = 0;
    virtual void ResetFontScale() = 0;

    // later methods exist on real object; we don't call them from our incomplete vtable beyond this
};
