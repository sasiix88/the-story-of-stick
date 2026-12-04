#include "Actor.h"
#include <algorithm>

Actor::Actor(const std::string& name,
             const Stats& stats, int level)
    : name(name),
      stats(stats),
      currentHP(stats.getMaxHP()),
      level(std::max(1, level)),
      lastDamageTaken(0) {}

void Actor::takeTurn(Actor& target) {
    target.takeDamage(stats.getAttackPower());
}

void Actor::takeDamage(int incomingDamage) {
    int damage = std::max(1, incomingDamage - stats.getDefense());
    currentHP  = std::max(0, currentHP - damage);
    lastDamageTaken = damage;
}

bool Actor::isAlive() const {
    return currentHP > 0;
}

void Actor::restoreHealth() {
    currentHP = stats.getMaxHP();
}

const std::string& Actor::getName() const { return name; }
const Stats& Actor::getStats() const       { return stats; }
int Actor::getCurrentHP() const            { return currentHP; }
int Actor::getMaxHP() const                { return stats.getMaxHP(); }
int Actor::getLevel() const                { return level; }
int Actor::getLastDamageTaken() const      { return lastDamageTaken; }

void Actor::increaseLevel() {
    ++level;
}

void Actor::increaseStats(int amount) {
    stats.increaseAll(amount);
    // Keep currentHP within the new max — never exceed it.
    currentHP = std::min(currentHP, stats.getMaxHP());
}

void Actor::setCurrentHP(int value) {
    currentHP = std::clamp(value, 0, stats.getMaxHP());
}