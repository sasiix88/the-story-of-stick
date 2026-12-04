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

protected:
    void increaseLevel();
    void increaseStats(int amount);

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

    // Used by save/load
    void setCurrentHP(int value);
};