#pragma once

// The training room: punch bags that swing when hit, and weights CJ can lift and carry
class Gym
{
public:
    static void Update(int dt);
    static void Draw();       // the LIFT buttons
    static bool IsTouching();
};
