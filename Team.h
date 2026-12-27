#pragma once

// Other agents and the receptionist around headquarters and the job site.
class Team
{
public:
    static void Update(int dt);
    static void Draw();          // TALK button and subtitles
    static bool IsTouching();
};
