#pragma once

#include <memory>
#include <string>
#include <vector>
#include "../Characters/Enemy.h"
#include "../Characters/Player.h"

class SpawnManager {
public:
    static bool isBossFloor(int floor);
    static std::string getRegionForFloor(int floor);

    static std::unique_ptr<Enemy> createEnemyForFloor(int floor,
                                                      const Player& player);

    static std::vector<std::unique_ptr<Enemy>> createEnemyGroup(
        int floor, const Player& player);
};
