#pragma once

// Thin wrappers around CLEO opcodes (via SAUtils ScriptCommand)
// Same style as Danilo's CleoFunctions (Mod Policia).

struct CVector
{
    float x, y, z;
};

class CleoFunctions
{
public:
    static bool PLAYER_DEFINED(int playerId);
    static int  GET_PLAYER_ACTOR(int playerId);
    static void GET_CHAR_COORDINATES(int charHandle, float* x, float* y, float* z);
    static CVector GET_PLAYER_POSITION();
    static float DISTANCE_BETWEEN_POINTS(float x1, float y1, float z1, float x2, float y2, float z2);
    static void SHOW_TEXT_BOX(const char* gxt);
    static void PRINT_HELP(const char* text);

    static int  CREATE_SPHERE(float x, float y, float z, float radius);
    static void DESTROY_SPHERE(int sphere);
    static int  CREATE_MARKER_AT(float x, float y, float z, int color, int display);
    static void DISABLE_MARKER(int blip);

    // Widget fallback for menu when native touch symbol is missing (Danilo uses this)
    static bool IS_WIDGET_PRESSED(int widgetId);
};
