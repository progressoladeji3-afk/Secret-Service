#pragma once

// Rank uniform and weapons.
class Kit
{
public:
    static void Wear(int rankIndex);   // clothes, armour, and queues the weapons
    static void Update();              // hands over weapons once their models load
    static const char* Name(int rankIndex);
    static const char* Guns(int rankIndex);
};
