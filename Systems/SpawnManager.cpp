#include "SpawnManager.h"
#include <stdexcept>
#include <map>

bool SpawnManager::isBossFloor(int floor) {
    return floor == 3 || floor == 6 || floor == 9;
}

std::string SpawnManager::getRegionForFloor(int floor) {
    if (floor < 1 || floor > 9) {
        throw std::out_of_range("Invalid floor");
    }
    if (floor <= 3)  return "Volcanic Depths";
    if (floor <= 6) return "Frozen Kingdom";
    return "Ancient Grand Hall";
}

namespace {

// Role-based stats, scaled by floor
Stats statsForRole(Enemy::Role role, int floor) {
    switch (role) {
        case Enemy::Role::Healer:
            // Fragile, weak punch, but keeps its party alive
            return Stats(2 + floor, 18 + floor * 6, floor / 3, 3 + floor / 2);
        case Enemy::Role::Archer:
            // Glass cannon: hits harder, less defense
            return Stats(5 + floor * 2, 20 + floor * 7, floor / 4, 4 + floor / 2);
        case Enemy::Role::Warrior:
        default:
            return Stats(4 + floor * 2, 25 + floor * 8, floor / 3, 3 + floor / 2);
    }
}

std::string nameForRole(Enemy::Role role) {
    switch (role) {
        case Enemy::Role::Healer: return "Healer";
        case Enemy::Role::Archer: return "Archer";
        default:                  return "Warrior";
    }
}

} // namespace

Enemy SpawnManager::createEnemyForFloor(
    int floor, const Player& player) {

    if (floor < 1 || floor > 9) {
        throw std::out_of_range("Invalid floor");
    }

    if (isBossFloor(floor)) {
        int hp = player.getMaxHP() * 2;

        Stats bossStats(
            player.getStats().getAttackPower(),
            hp,
            player.getStats().getDefense() + 3,
            player.getStats().getSpeed()
        );

        std::string bossName =
            floor == 9 ? "The Final Guardian" :
            floor == 6 ? "Frost Sovereign" :
                          "Inferno King";

        return Enemy(bossName, bossStats,
                     floor, floor, true);
    }

    Stats stats = statsForRole(Enemy::Role::Warrior, floor);
    return Enemy(nameForRole(Enemy::Role::Warrior),
                 stats, floor + 1, floor, false);
}

std::vector<Enemy> SpawnManager::createEnemyGroup(
    int floor, const Player& player) {

    if (floor < 1 || floor > 9) {
        throw std::out_of_range("Invalid floor");
    }

    std::vector<Enemy> group;

    // ---------------- Boss floors (3, 6, 9) ----------------
    if (isBossFloor(floor)) {
        // Fixed stats per boss (see docs/FEATURES.md and the boss design doc)
        Stats bossStats;
        std::string bossName;

        if (floor == 3) {
            bossStats = Stats(16, 150, 2, 3);   // Smash power, HP, def, speed
            bossName  = "Inferno King";
        } else if (floor == 6) {
            bossStats = Stats(15, 200, 4, 5);   // Ice Lance power
            bossName  = "Frost Sovereign";
        } else {
            bossStats = Stats(20, 260, 5, 7);   // Gilded Slash power
            bossName  = "The Final Guardian";
        }

        group.emplace_back(bossName, bossStats,
                           floor, floor, true);
        return group;
    }

    // ---------------- Regular floors: fixed party composition ----------------
    std::vector<Enemy::Role> party;

    switch (floor) {
        case 1: party = { Enemy::Role::Warrior }; break;                       // easy intro
        case 2: party = { Enemy::Role::Warrior, Enemy::Role::Warrior }; break; // a little harder
        case 4: party = { Enemy::Role::Warrior, Enemy::Role::Healer }; break;  // first sustain fight
        case 5: party = { Enemy::Role::Warrior,
                          Enemy::Role::Warrior,
                          Enemy::Role::Healer }; break;                        // kill the healer first
        case 7: party = { Enemy::Role::Warrior, Enemy::Role::Archer }; break;
        case 8: party = { Enemy::Role::Warrior,
                          Enemy::Role::Archer,
                          Enemy::Role::Healer }; break;                        // harder than 7
        default: party = { Enemy::Role::Warrior }; break;
    }

    // Number duplicates ("Healer 1", "Healer 2")
    std::map<Enemy::Role, int> counts;

    for (Enemy::Role role : party) {
        Stats stats = statsForRole(role, floor);
        std::string name = nameForRole(role);

        ++counts[role];
        if (counts[role] > 1) {
            name += " " + std::to_string(counts[role]);
        }

        group.emplace_back(name, stats,
                           floor + 1, floor, false, role);
    }
    return group;
}
