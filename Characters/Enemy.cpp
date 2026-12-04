
#include "Enemy.h"
#include <iostream>

Enemy::Enemy(const std::string& name,
             const Stats& stats,
             int level,
             int floorNumber,
             bool boss,
             Role role)
    : Actor(name, stats, level),
      boss(boss),
      floorNumber(floorNumber),
      role(boss ? Role::Boss : role) {}

bool Enemy::isBoss() const {
    return boss;
}

int Enemy::getFloorNumber() const {
    return floorNumber;
}

Enemy::Role Enemy::getRole() const {
    return role;
}

void Enemy::takeTurn(Actor& target) {
    std::cout << getName() << " attacks!\n";
    Actor::takeTurn(target);
}

Boss::Boss(const std::string& name,
           const Stats& stats,
           int level,
           int floorNumber)
    : Enemy(name, stats, level, floorNumber, true) {}

void Boss::takeTurn(Actor& target) {
    std::cout << getName()
              << " performs a powerful attack!\n";

    target.takeDamage(getStats().getAttackPower() + 2);
}
