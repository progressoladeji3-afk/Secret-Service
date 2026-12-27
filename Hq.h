#pragma once

// City Hall outside: three service vehicles, flags and the emblem.
class Hq
{
public:
    static void Init();
    static void Update(int dt);
    static void Draw();       // floating emblem and service flag
    static void PlaceNext();  // saves CJ's spot and facing for the next item
};
