#include "Stats.h"
#include <algorithm>

Stats::Stats(int attack, int health, int defenseValue,
             int speedValue)
    : attackPower(std::max(1, attack)),
      maxHP(std::max(1, health)),
      defense(std::max(0, defenseValue)),
      speed(std::max(1, speedValue)) {}

int Stats::getAttackPower() const { return attackPower; }
int Stats::getMaxHP() const        { return maxHP; }
int Stats::getDefense() const      { return defense; }
int Stats::getSpeed() const        { return speed; }

void Stats::increaseAll(int amount) {
    if (amount <= 0) return;
    attackPower += amount;
    maxHP       += amount;
    defense     += amount;
    speed       += amount;
}