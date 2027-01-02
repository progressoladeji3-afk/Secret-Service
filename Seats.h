#pragma once

// The free chairs in the headquarters: CJ can sit down and stand up again
class Seats
{
public:
    static void Update(int dt);
    static void Draw();
    static bool IsTouching();
    static bool IsSitting();
};
