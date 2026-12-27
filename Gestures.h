#pragma once

#include <string>

// Body language that goes with the voices.
class Gestures
{
public:
    static void OnLine(const std::string& line, int speaker, int ms);
    static float Loudness(int character); // 1 beside them, fading to silent far away
};
