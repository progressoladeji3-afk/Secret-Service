#include "Gestures.h"
#include "Utils/Audio.h"
#include "Utils/CleoFunctions.h"

#include <cmath>

void Gestures::OnLine(const std::string& line, int speaker, int ms)
{
    if (ms <= 0 || !CleoFunctions::PLAYER_DEFINED(0)) return;

    if (speaker == Audio::PLAYER)
    {
        if (CleoFunctions::IS_PLAYER_IN_ANY_CAR(0)) return;
        const int cj = CleoFunctions::GET_PLAYER_ACTOR(0);
        // "reply" lines are face to face; everything else CJ says is into the earpiece
        const bool face = line.compare(0, 5, "reply") == 0 ||
                          line.compare(0, 6, "cjmove") == 0 || line.compare(0, 4, "halt") == 0;
        CleoFunctions::PLAY_UPPER_ANIM(cj, face ? "IDLE_chat" : "phone_talk", ms);
    }
    else if (speaker > 0 && CleoFunctions::CHAR_ALIVE(speaker))
    {
        // "radio" lines are dispatch calling that agent: hand to the ear
        const bool radio = line.compare(0, 5, "radio") == 0;
        CleoFunctions::PLAY_ANIM(speaker, radio ? "phone_talk" : "IDLE_chat", ms);
    }
}

float Gestures::Loudness(int character)
{
    if (!CleoFunctions::CHAR_EXISTS(character)) return 0.0f;
    const CVector p = CleoFunctions::GET_PLAYER_POSITION();
    float x = 0, y = 0, z = 0;
    CleoFunctions::GET_CHAR_COORDINATES(character, &x, &y, &z);
    const float d = CleoFunctions::DISTANCE_BETWEEN_POINTS(p.x, p.y, p.z, x, y, z);
    const float v = 1.0f - (d - 3.0f) / 27.0f;
    return v > 1.0f ? 1.0f : (v < 0.0f ? 0.0f : v);
}
