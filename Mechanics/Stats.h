#pragma once

class Stats {
private:
    int attackPower;
    int maxHP;
    int defense;
    int speed;

public:
    Stats(int attack = 1, int health = 10,
          int defenseValue = 0, int speedValue = 1);

    int getAttackPower() const;
    int getMaxHP() const;
    int getDefense() const;
    int getSpeed() const;

    void increaseAll(int amount);
};