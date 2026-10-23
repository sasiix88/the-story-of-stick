
#pragma once

#include <string>

class Pets {
private:
    std::string name;
    int attackBonus;
    int defenseBonus;

public:
    Pets(const std::string& name,
         int attackBonus = 0,
         int defenseBonus = 0);

    const std::string& getName() const;
    int getAttackBonus() const;
    int getDefenseBonus() const;
};
