
#pragma once

class Player;

class Progression {
public:
    static int experienceRequiredForNextLevel(int level);
    static void awardExperience(Player& player, int amount);
};
