#pragma once

#include <string>
#include "../Mechanics/Stats.h"

class Actor {
private:
    std::string name;
    Stats stats;
    int currentHP;
    int level;
    int lastDamageTaken;

    // Status effects shared by players and enemies
    int burnTurns;
    int burnPerTurn;
    int stunTurns;

protected:
    void increaseLevel();
    void increaseStats(int amount);

    // Defense actually used when taking a hit (subclasses can buff it)
    virtual int effectiveDefense() const;

public:
    Actor(const std::string& name, const Stats& stats,
          int level = 1);

    virtual ~Actor() = default;

    virtual void takeTurn(Actor& target);
    void takeDamage(int incomingDamage);

    bool isAlive() const;
    void restoreHealth();

    const std::string& getName() const;
    const Stats& getStats() const;
    int getCurrentHP() const;
    int getMaxHP() const;
    int getLevel() const;
    int getLastDamageTaken() const;

    // Status effects
    void applyBurn(int turns, int damagePerTurn);
    void applyStun(int turns);
    bool isBurning() const;
    bool isStunned() const;
    int getBurnDamage() const;
    bool tickBurn();      // one turn of burn damage; true if it ticked
    void consumeStun();   // skip a stunned turn

    // Used by save/load
    void setCurrentHP(int value);
};
