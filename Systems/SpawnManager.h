#pragma once

#include <string>
#include <vector>
#include "../Characters/Enemy.h"
#include "../Characters/Player.h"

class SpawnManager {
public:
    static bool isBossFloor(int floor);
    static std::string getRegionForFloor(int floor);

    static Enemy createEnemyForFloor(int floor,
                                     const Player& player);

    static std::vector<Enemy> createEnemyGroup(
        int floor,
        const Player& player);
};