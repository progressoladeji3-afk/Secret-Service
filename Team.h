#pragma once

// Other agents and the receptionist: they walk, talk to each other and to CJ.
class Team
{
public:
    static void Update(int dt);
    static void Draw();          // TALK and RADIO buttons, subtitles
    static bool IsTouching();
    static int Receptionist();
    static int Lifter();   // the agent at the weights, 0 if not there
    static bool AgentNear(float x, float y, float range, float level = -1000.0f); // for the gate sensor
    static void Welcome(bool agent);
    static void DeskSay(const char* line, int ms); // the receptionist greets CJ
};
