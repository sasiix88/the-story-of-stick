
#include "Pets.h"

Pets::Pets(const std::string& name,
           int attackBonus,
           int defenseBonus)
    : name(name),
      attackBonus(attackBonus),
      defenseBonus(defenseBonus) {}

const std::string& Pets::getName() const {
    return name;
}

int Pets::getAttackBonus() const {
    return attackBonus;
}

int Pets::getDefenseBonus() const {
    return defenseBonus;
}
