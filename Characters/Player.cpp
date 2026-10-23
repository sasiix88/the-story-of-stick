#include "Player.h"
#include <algorithm>

Player::Player(const std::string& name,
               const std::string& className,
               const Stats& stats)
    : Actor(name, stats, 1),
      className(className),
      experience(0),
      floor(1),
      mana(20),
      maxMana(20),
      healCharges(2) {
    unlockSkillsForLevel();
}

const std::string& Player::getClassName() const { return className; }
int Player::getExperience() const               { return experience; }
int Player::getFloor() const                    { return floor; }
int Player::getMana() const                     { return mana; }
int Player::getMaxMana() const                  { return maxMana; }
int Player::getHealCharges() const              { return healCharges; }

void Player::setFloor(int value) {
    if (value >= 1 && value <= 15) {
        floor = value;
    }
}

void Player::setExperience(int value) {
    experience = std::max(0, value);
}

void Player::gainExperience(int amount) {
    if (amount <= 0) return;

    experience += amount;

    // Loop safely: guard against a run-away if experienceRequired == 0.
    while (experience >= 100 * getLevel() * getLevel()) {
        int required = 100 * getLevel() * getLevel();
        if (required <= 0) break;
        experience -= required;
        levelUp();
    }
}

void Player::levelUp() {
    increaseLevel();
    increaseStats(1);
    // No free full heal anymore — restoreHealth() removed.
    // Instead, top up the player's resource pools.
    refillHealCharges();
    restoreMana();

    unlockSkillsForLevel();
}

void Player::unlockSkillsForLevel() {
    if (getLevel() >= 1) {
        if (className == "Warrior")      addSkill("Heavy Strike");
        else if (className == "Mage")    addSkill("Firebolt");
        else if (className == "Archer")  addSkill("Precise Shot");
    }

    if (getLevel() >= 3) {
        if (className == "Warrior")      addSkill("Shield Wall");
        else if (className == "Mage")    addSkill("Frost Nova");
        else if (className == "Archer")  addSkill("Rapid Shot");
    }
}

void Player::addSkill(const std::string& skill) {
    auto it = std::find(unlockedSkills.begin(),
                        unlockedSkills.end(),
                        skill);
    if (it == unlockedSkills.end()) {
        unlockedSkills.push_back(skill);
    }
}

bool Player::spendMana(int amount) {
    if (mana < amount) return false;
    mana -= amount;
    return true;
}

bool Player::spendHealCharge() {
    if (healCharges <= 0) return false;
    --healCharges;
    return true;
}

void Player::restoreMana() {
    mana = maxMana;
}

void Player::refillHealCharges() {
    healCharges = 2;
}

const std::vector<std::string>&
Player::getUnlockedSkills() const {
    return unlockedSkills;
}