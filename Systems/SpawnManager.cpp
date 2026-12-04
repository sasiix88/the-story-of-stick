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
    // Damage scales up after each boss: floors 1-3, 4-6, 7-9
    int zone = floor <= 3 ? 0 : floor <= 6 ? 1 : 2;

    switch (role) {
        case Enemy::Role::Healer:
            // Fragile, weakest punch, but keeps its party alive
            return Stats(3 + floor + zone, 18 + floor * 6, floor / 3, 3 + floor / 2);
        case Enemy::Role::Archer:
            // Glass cannon: hits harder, less defense
            return Stats(5 + floor * 2 + (zone == 2 ? 3 : 0),
                         20 + floor * 7, floor / 4, 4 + floor / 2);
        case Enemy::Role::Warrior:
        default:
            return Stats(4 + floor * 2 + zone * 2,
                         25 + floor * 8, floor / 3, 3 + floor / 2);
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

std::unique_ptr<Enemy> SpawnManager::createEnemyForFloor(
    int floor, const Player& player) {

    if (floor < 1 || floor > 9) {
        throw std::out_of_range("Invalid floor");
    }

    if (isBossFloor(floor)) {
        if (floor == 3) {
            return std::make_unique<InfernoKing>(
                "Inferno King", Stats(16, 150, 2, 3), floor, floor);
        } else if (floor == 6) {
            return std::make_unique<FrostSovereign>(
                "Frost Sovereign", Stats(15, 200, 4, 5), floor, floor);
        } else {
            return std::make_unique<FinalGuardian>(
                "The Final Guardian", Stats(20, 260, 5, 7), floor, floor);
        }
    }

    Stats stats = statsForRole(Enemy::Role::Warrior, floor);
    return std::make_unique<Warrior>(
        nameForRole(Enemy::Role::Warrior), stats, floor + 1, floor);
}

std::vector<std::unique_ptr<Enemy>> SpawnManager::createEnemyGroup(
    int floor, const Player& player) {

    if (floor < 1 || floor > 9) {
        throw std::out_of_range("Invalid floor");
    }

    std::vector<std::unique_ptr<Enemy>> group;

    // ---------------- Boss floors (3, 6, 9) ----------------
    if (isBossFloor(floor)) {
        if (floor == 3) {
            group.push_back(std::make_unique<InfernoKing>(
                "Inferno King", Stats(16, 150, 2, 3), floor, floor));
        } else if (floor == 6) {
            group.push_back(std::make_unique<FrostSovereign>(
                "Frost Sovereign", Stats(15, 200, 4, 5), floor, floor));
        } else {
            group.push_back(std::make_unique<FinalGuardian>(
                "The Final Guardian", Stats(20, 260, 5, 7), floor, floor));
        }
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

        switch (role) {
            case Enemy::Role::Healer:
                group.push_back(std::make_unique<Healer>(
                    name, stats, floor + 1, floor));
                break;
            case Enemy::Role::Archer:
                group.push_back(std::make_unique<Archer>(
                    name, stats, floor + 1, floor));
                break;
            default:
                group.push_back(std::make_unique<Warrior>(
                    name, stats, floor + 1, floor));
                break;
        }
    }
    return group;
}
