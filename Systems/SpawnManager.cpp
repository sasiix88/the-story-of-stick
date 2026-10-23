#include "SpawnManager.h"
#include <stdexcept>

bool SpawnManager::isBossFloor(int floor) {
    return floor == 5 || floor == 10 || floor == 15;
}

std::string SpawnManager::getRegionForFloor(int floor) {
    if (floor < 1 || floor > 15) {
        throw std::out_of_range("Invalid floor");
    }
    if (floor <= 5)  return "Volcanic Depths";
    if (floor <= 10) return "Frozen Kingdom";
    return "Ancient Grand Hall";
}

Enemy SpawnManager::createEnemyForFloor(
    int floor, const Player& player) {

    if (floor < 1 || floor > 15) {
        throw std::out_of_range("Invalid floor");
    }

    bool boss = isBossFloor(floor);

    int enemyLevel = floor + 1;
    int hp         = 20 + floor * 8;
    int attack     = 3 + floor * 2;
    int defense    = floor / 3;
    int speed      = 3 + floor / 2;

    if (boss) {
        hp      = player.getMaxHP() * 2;
        attack  = player.getStats().getAttackPower();
        defense = player.getStats().getDefense() + 3;
        speed   = player.getStats().getSpeed();
    }

    Stats stats(attack, hp, defense, speed);

    std::string name = boss
        ? "Floor Boss"
        : "Floor " + std::to_string(floor) + " Enemy";

    return Enemy(name, stats, enemyLevel, floor, boss);
}

std::vector<Enemy> SpawnManager::createEnemyGroup(
    int floor, const Player& player) {

    if (floor < 1 || floor > 15) {
        throw std::out_of_range("Invalid floor");
    }

    std::vector<Enemy> group;

    if (isBossFloor(floor)) {
        int hp = player.getMaxHP() * 2;

        Stats bossStats(
            player.getStats().getAttackPower(),
            hp,
            player.getStats().getDefense() + 3,
            player.getStats().getSpeed()
        );

        std::string bossName =
            floor == 15 ? "The Final Guardian" :
            floor == 10 ? "Frost Sovereign" :
                          "Inferno King";

        group.emplace_back(bossName, bossStats,
                           floor, floor, true);
        return group;
    }

    int count = 2 + floor % 3;

    for (int i = 0; i < count; ++i) {
        int hp      = 20 + floor * 8;
        int attack  = 3 + floor * 2;
        int defense = floor / 3;
        int speed   = 3 + floor / 2;

        Stats enemyStats(attack, hp, defense, speed);

        group.emplace_back(
            "Enemy " + std::to_string(i + 1),
            enemyStats,
            floor + 1,
            floor,
            false
        );
    }
    return group;
}