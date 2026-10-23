
#pragma once

#include "Actor.h"

class Enemy : public Actor {
private:
    bool boss;
    int floorNumber;

public:
    Enemy(const std::string& name,
          const Stats& stats,
          int level,
          int floorNumber,
          bool boss = false);

    bool isBoss() const;
    int getFloorNumber() const;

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
