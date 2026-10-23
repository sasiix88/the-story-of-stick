#pragma once

#include "Actor.h"
#include <string>
#include <vector>

class Player : public Actor {
private:
    std::string className;
    int experience;
    int floor;
    int mana;
    int maxMana;
    int healCharges;
    std::vector<std::string> unlockedSkills;

public:
    Player(const std::string& name,
           const std::string& className,
           const Stats& stats);

    const std::string& getClassName() const;
    int getExperience() const;
    int getFloor() const;
    int getMana() const;
    int getMaxMana() const;
    int getHealCharges() const;

    void setFloor(int value);
    void setExperience(int value);

    void gainExperience(int amount);
    void levelUp();
    void unlockSkillsForLevel();
    void addSkill(const std::string& skill);

    bool spendMana(int amount);
    bool spendHealCharge();
    void restoreMana();
    void refillHealCharges();

    const std::vector<std::string>& getUnlockedSkills() const;
};