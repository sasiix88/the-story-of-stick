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
      healCharges(2),
      shieldTurns(0),
      shieldCooldown(0),
      healSpellTurns(0),
      healSpellCooldown(0),
      arrowRainCooldown(0),
      lastTurnHeal(0) {
    unlockSkillsForFloor();
}

const std::string& Player::getClassName() const { return className; }
int Player::getExperience() const               { return experience; }
int Player::getFloor() const                    { return floor; }
int Player::getMana() const                    { return mana; }
int Player::getHealCharges() const              { return healCharges; }

int Player::bossesDefeated() const {
    if (floor >= 7) return 2;
    if (floor >= 4) return 1;
    return 0;
}

int Player::getMaxMana() const {
    return 20 + 5 * bossesDefeated();
}

int Player::manaRegenPerTurn() const {
    return bossesDefeated();
}

void Player::setFloor(int value) {
    if (value >= 1 && value <= 9) {
        floor = value;
        unlockSkillsForFloor();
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

    unlockSkillsForFloor();
}

// Skills unlock by progress through the tower, not by level:
// the base skill from the start, one skill after each boss.
void Player::unlockSkillsForFloor() {
    if (className == "Warrior") {
        addSkill("Hack and Slash");
        if (floor >= 4) addSkill("Shield");
        if (floor >= 7) addSkill("Shield Bash");
    } else if (className == "Mage") {
        addSkill("Random Spell I Found On The Ground");
        if (floor >= 4) addSkill("Fireball");
        if (floor >= 7) addSkill("Healing Spell");
    } else if (className == "Archer") {
        addSkill("Knife Attack");
        if (floor >= 4) addSkill("Fire Arrow");
        if (floor >= 7) addSkill("Arrow Rain");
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
    mana = getMaxMana();
}

void Player::refillHealCharges() {
    healCharges = 2 + bossesDefeated();
}

void Player::drinkPotion() {
    // 70% of max HP: usually enough to top up, never a guaranteed full heal
    setCurrentHP(getCurrentHP() + getMaxHP() * 7 / 10);
}

void Player::tickPlayerTurn() {
    lastTurnHeal = 0;

    // Mana regenerates only after the first boss
    mana = std::min(getMaxMana(), mana + manaRegenPerTurn());

    // Healing Spell: 25% of max HP per turn for 2 turns, then 2 turns recovery
    if (healSpellTurns > 0) {
        int before = getCurrentHP();
        setCurrentHP(before + getMaxHP() / 4);
        lastTurnHeal = getCurrentHP() - before;
        --healSpellTurns;
        if (healSpellTurns == 0) healSpellCooldown = 2;
    } else if (healSpellCooldown > 0) {
        --healSpellCooldown;
    }

    // Shield: lasts 2 turns, then 1 turn before it can be reused
    if (shieldTurns > 0) {
        --shieldTurns;
        if (shieldTurns == 0) shieldCooldown = 1;
    } else if (shieldCooldown > 0) {
        --shieldCooldown;
    }

    if (arrowRainCooldown > 0) --arrowRainCooldown;
}

void Player::resetBattleState() {
    shieldTurns = 0;
    shieldCooldown = 0;
    healSpellTurns = 0;
    healSpellCooldown = 0;
    arrowRainCooldown = 0;
    lastTurnHeal = 0;
}

bool Player::activateShield() {
    if (shieldTurns > 0 || shieldCooldown > 0) return false;
    if (!spendMana(4)) return false;
    shieldTurns = 2;
    return true;
}

int Player::getShieldDefense() const {
    if (shieldTurns <= 0) return 0;
    return floor >= 7 ? 8 : 4;
}

int Player::getShieldTurns() const {
    return shieldTurns;
}

bool Player::activateHealSpell() {
    if (healSpellTurns > 0 || healSpellCooldown > 0) return false;
    if (!spendMana(3)) return false;
    healSpellTurns = 2;
    return true;
}

bool Player::activateArrowRain() {
    if (arrowRainCooldown > 0) return false;
    if (!spendMana(4)) return false;
    arrowRainCooldown = 2;
    return true;
}

int Player::getArrowRainCooldown() const {
    return arrowRainCooldown;
}

int Player::getLastTurnHeal() const {
    return lastTurnHeal;
}

int Player::effectiveDefense() const {
    return Actor::effectiveDefense() + getShieldDefense();
}

const std::vector<std::string>&
Player::getUnlockedSkills() const {
    return unlockedSkills;
}
