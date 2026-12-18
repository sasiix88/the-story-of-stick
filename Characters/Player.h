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
    int healCharges;
    std::vector<std::string> unlockedSkills;

    // Skill state, owned by the player and ticked once per player turn
    int shieldTurns;         // Shield: defense buff turns remaining
    int shieldCooldown;      // Shield: turns before it can be reused
    int healSpellTurns;      // Healing Spell: turns of healing remaining
    int healSpellCooldown;   // Healing Spell: recovery turns remaining
    int arrowRainCooldown;   // Arrow Rain: turns until ready again
    int lastTurnHeal;         // HP restored by the healing spell last tick

    // Bosses live on floors 3, 6 and 9: being on floor 4+ means boss 1
    // is defeated, floor 7+ means boss 2 is defeated.
    int bossesDefeated() const;

public:
    Player(const std::string& name,
           const std::string& className,
           const Stats& stats);

    const std::string& getClassName() const;
    int getExperience() const;
    int getFloor() const;
    int getMana() const;
    int getMaxMana() const;        // 20 / 25 / 30 by bosses defeated
    int manaRegenPerTurn() const; // 0 / 1 / 2 by bosses defeated
    int getHealCharges() const;

    void setFloor(int value);
    void setExperience(int value);

    void gainExperience(int amount);
    void levelUp();
    void unlockSkillsForFloor();
    void addSkill(const std::string& skill);

    bool spendMana(int amount);
    bool spendHealCharge();
    void restoreMana();
    void refillHealCharges();   // 2 / 3 / 4 by bosses defeated
    void drinkPotion();         // heal 70% of max HP

    // Per-turn upkeep: mana regen, healing spell, shield, cooldowns
    void tickPlayerTurn();
    void resetBattleState();    // called when a new floor starts

    // Skills
    bool activateShield();
    int getShieldDefense() const;   // +4 (+8 after boss 2) while active
    int getShieldTurns() const;
    bool activateHealSpell();
    bool activateArrowRain();
    int getArrowRainCooldown() const;
    int getLastTurnHeal() const;

    int effectiveDefense() const override;

    const std::vector<std::string>& getUnlockedSkills() const;
};
