#pragma once

#include <string>

// Voices, played through the BASS plugin from SecretService/audios2/.
// Lines are queued so they never overlap. A line can belong to a character:
// it then gets quieter the farther CJ is from them.
class Audio
{
public:
    static const int RADIO = 0;   // dispatch in CJ's earpiece
    static const int PLAYER = -1; // CJ himself

    static void Init();
    static bool Ready();
    static bool Busy();
    static void Say(const std::string& line, int speaker = RADIO); // line_1, line_2... at random
    static bool FaceToFace(const std::string& line); // not said over the radio
    static void Stop();
    static void Update(bool gamePaused);
};
