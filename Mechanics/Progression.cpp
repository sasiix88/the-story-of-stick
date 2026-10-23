
#include "Progression.h"
#include "../Characters/Player.h"
#include <iostream>

int Progression::experienceRequiredForNextLevel(int level) {
    return 100 * level * level;
}

void Progression::awardExperience(Player& player, int amount) {
    player.gainExperience(amount);

    std::cout << "Experience gained: " << amount << "\n"
              << "Current level: " << player.getLevel() << "\n"
              << "XP toward next level: "
              << player.getExperience() << "/"
              << experienceRequiredForNextLevel(
                     player.getLevel())
              << "\n";
}
