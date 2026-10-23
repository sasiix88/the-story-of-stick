
#include "StatSheet.h"
#include "../Characters/Player.h"
#include <iostream>

void StatsSheet::display(const Player& player) {
    const Stats& stats = player.getStats();

    std::cout << "\n===== CHARACTER STATUS =====\n"
              << "Class: " << player.getClassName() << "\n"
              << "Level: " << player.getLevel() << "\n"
              << "Experience: " << player.getExperience() << "\n"
              << "Floor: " << player.getFloor() << "\n"
              << "HP: " << player.getCurrentHP()
              << "/" << player.getMaxHP() << "\n"
              << "Attack: " << stats.getAttackPower() << "\n"
              << "Defense: " << stats.getDefense() << "\n"
              << "Speed: " << stats.getSpeed() << "\n"
              << "Skills: ";

    for (const std::string& skill : player.getUnlockedSkills()) {
        std::cout << skill << ", ";
    }

    std::cout << "\n============================\n";
}
