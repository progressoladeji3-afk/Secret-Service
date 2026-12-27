#pragma once

// Other agents and the receptionist: they walk, talk to each other and to CJ.
class Team
{
public:
    static void Update(int dt);
    static void Draw();          // TALK and RADIO buttons, subtitles
    static bool IsTouching();
    static void Welcome(bool agent); // the receptionist greets CJ
};
