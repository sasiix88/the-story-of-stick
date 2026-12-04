#pragma once

#include "Actor.h"

class Enemy : public Actor {
public:
    // What this enemy does in battle
    enum class Role {
        Warrior,   // attacks the player
        Healer,    // heals other enemies in its party
        Archer,    // attacks, and heals itself when badly wounded
        Boss
    };

private:
    bool boss;
    int floorNumber;
    Role role;

public:
    Enemy(const std::string& name,
          const Stats& stats,
          int level,
          int floorNumber,
          bool boss = false,
          Role role = Role::Warrior);

    bool isBoss() const;
    int getFloorNumber() const;
    Role getRole() const;

    void takeTurn(Actor& target) override;
};

class Boss : public Enemy {
public:
    Boss(const std::string& name,
         const Stats& stats,
         int level,
         int floorNumber);

    void takeTurn(Actor& target) override;
};
