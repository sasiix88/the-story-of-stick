#include "Actor.h"
#include <algorithm>
#include "../Mechanics/CombatMath.h"

Actor::Actor(const std::string& name,
             const Stats& stats, int level)
    : name(name),
      stats(stats),
      currentHP(stats.getMaxHP()),
      level(std::max(1, level)),
      lastDamageTaken(0),
      burnTurns(0),
      burnPerTurn(0),
      stunTurns(0) {}

void Actor::takeTurn(Actor& target) {
    target.takeDamage(stats.getAttackPower());
}

int Actor::effectiveDefense() const {
    return stats.getDefense();
}

void Actor::takeDamage(int incomingDamage) {
    int damage = combat::damageAfterDefense(incomingDamage,
                                            effectiveDefense());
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

void Actor::applyBurn(int turns, int damagePerTurn) {
    burnTurns = turns;
    burnPerTurn = damagePerTurn;
}

void Actor::applyStun(int turns) {
    stunTurns = std::max(stunTurns, turns);
}

bool Actor::isBurning() const { return burnTurns > 0; }
bool Actor::isStunned() const { return stunTurns > 0; }
int Actor::getBurnDamage() const { return burnPerTurn; }

bool Actor::tickBurn() {
    if (burnTurns <= 0) return false;
    --burnTurns;
    setCurrentHP(getCurrentHP() - burnPerTurn);
    return true;
}

void Actor::consumeStun() {
    if (stunTurns > 0) --stunTurns;
}

void Actor::increaseLevel() {
    ++level;
}

void Actor::increaseStats(int amount) {
    stats.increaseAll(amount);
    // Keep currentHP within the new max - never exceed it.
    currentHP = std::min(currentHP, stats.getMaxHP());
}

void Actor::setCurrentHP(int value) {
    currentHP = combat::clamp(value, 0, stats.getMaxHP());
}
