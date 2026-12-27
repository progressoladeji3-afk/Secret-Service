#pragma once

// Radio voices, played through the BASS plugin from SecretService/audios/
// the same way Mod Policia does it. Lines are queued so they never overlap.
class Audio
{
public:
    static void Init();                    // unpacks the voice files
    static bool Ready();
    static void Say(const char* line);     // plays line_1, line_2... at random
    static void Stop();                    // drops anything playing or waiting
    static void Update(bool gamePaused);
};
