#include "Enemy.h"
#include <cstdlib>

// ---------------- Enemy base ----------------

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

void Enemy::setParty(std::vector<std::unique_ptr<Enemy>>* p) {
    party = p;
}

void Enemy::setLast(ActionKind kind, int value, int targetIndex,
                     const std::string& text) {
    lastKind = kind;
    lastValue = value;
    lastTargetIndex = targetIndex;
    lastText = text;
}

Enemy::ActionKind Enemy::getLastKind() const { return lastKind; }
int Enemy::getLastValue() const { return lastValue; }
int Enemy::getLastTargetIndex() const { return lastTargetIndex; }
const std::string& Enemy::getLastText() const { return lastText; }

// Default behavior: a plain attack. Subclasses override this.
void Enemy::takeTurn(Actor& target) {
    setLast(ActionKind::Attack, getStats().getAttackPower(), -1,
            getName() + " attacks!");
    Actor::takeTurn(target);
}

// ---------------- Regular enemies ----------------

Warrior::Warrior(const std::string& name, const Stats& stats,
                 int level, int floorNumber)
    : Enemy(name, stats, level, floorNumber, false, Role::Warrior) {}

void Warrior::takeTurn(Actor& target) {
    setLast(ActionKind::Attack, getStats().getAttackPower(), -1,
            getName() + " swings at you!");
    Actor::takeTurn(target);
}

Healer::Healer(const std::string& name, const Stats& stats,
               int level, int floorNumber)
    : Enemy(name, stats, level, floorNumber, false, Role::Healer) {}

void Healer::takeTurn(Actor& target) {
    // Regenerate heal charges: 2 turns after running out restores all 3
    if (healCharges == 0) {
        ++regenTurns;
        if (regenTurns >= 2) {
            healCharges = 3;
            regenTurns = 0;
        }
    }

    // Heal the most wounded OTHER party member (charges are limited)
    if (party != nullptr && healCharges > 0) {
        int best = -1;
        int mostMissing = 0;

        for (std::size_t i = 0; i < party->size(); ++i) {
            Enemy* ally = (*party)[i].get();
            if (ally == this || !ally->isAlive()) continue;

            int missing = ally->getMaxHP() - ally->getCurrentHP();
            if (missing > mostMissing) {
                mostMissing = missing;
                best = static_cast<int>(i);
            }
        }

        if (best >= 0) {
            --healCharges;
            Enemy* ally = (*party)[best].get();
            int heal = 8 + getFloorNumber() * 2;
            int before = ally->getCurrentHP();
            ally->setCurrentHP(before + heal);
            int healed = ally->getCurrentHP() - before;

            setLast(ActionKind::HealAlly, healed, best,
                    getName() + " heals " + ally->getName() + "!");
            return;
        }
    }

    // Nothing to heal: weak, half-hearted attack
    setLast(ActionKind::Attack, getStats().getAttackPower(), -1,
            getName() + " attacks half-heartedly!");
    Actor::takeTurn(target);
}

Archer::Archer(const std::string& name, const Stats& stats,
               int level, int floorNumber)
    : Enemy(name, stats, level, floorNumber, false, Role::Archer) {}

void Archer::takeTurn(Actor& target) {
    if (healCooldown > 0) --healCooldown;

    // Badly wounded: bandage up instead of attacking (once every 5 turns)
    if (getCurrentHP() < getMaxHP() / 2 && healCooldown <= 0) {
        healCooldown = 5;
        int heal = 8 + getFloorNumber() * 2;
        int before = getCurrentHP();
        setCurrentHP(before + heal);
        int healed = getCurrentHP() - before;

        setLast(ActionKind::HealSelf, healed, -1,
                getName() + " bandages up!");
        return;
    }

    setLast(ActionKind::Attack, getStats().getAttackPower(), -1,
            getName() + " fires an arrow at you!");
    Actor::takeTurn(target);
}

// ---------------- Bosses ----------------

Boss::Boss(const std::string& name, const Stats& stats,
           int level, int floorNumber)
    : Enemy(name, stats, level, floorNumber, true, Role::Boss) {}

// ---- Inferno King (floor 3): stupid and angry, only attacks ----

InfernoKing::InfernoKing(const std::string& name, const Stats& stats,
                         int level, int floorNumber)
    : Boss(name, stats, level, floorNumber) {}

void InfernoKing::takeTurn(Actor& target) {
    ++turnsTaken;

    if (!enraged && getCurrentHP() < getMaxHP() * 3 / 10) {
        enraged = true;
        setLast(ActionKind::Enrage, 0, -1,
                "The Inferno King is ENRAGED! He will only Smash now!");
        return;
    }

    bool smash = enraged || (std::rand() % 3 != 0);
    if (smash) {
        setLast(ActionKind::Attack, 16, -1,
                "The Inferno King SMASHES you with his metal club!");
        target.takeDamage(16);
    } else {
        setLast(ActionKind::Attack, 11, -1,
                "The Inferno King throws a burning skull at you!");
        target.takeDamage(11);
    }
}

// ---- Frost Sovereign (floor 6): calculating mage ----

FrostSovereign::FrostSovereign(const std::string& name, const Stats& stats,
                               int level, int floorNumber)
    : Boss(name, stats, level, floorNumber) {}

void FrostSovereign::takeTurn(Actor& target) {
    ++turnsTaken;
    if (frostbiteCd > 0) --frostbiteCd;

    // One-time Glacial Mend when the player almost has the win
    if (!mendUsed && getCurrentHP() < getMaxHP() / 4) {
        mendUsed = true;
        int heal = getMaxHP() * 35 / 100;
        int before = getCurrentHP();
        setCurrentHP(before + heal);
        int healed = getCurrentHP() - before;

        setLast(ActionKind::HealSelf, healed, -1,
                "The Frost Sovereign knits his wounds with ice!");
        return;
    }

    // Frostbite: freeze the player, once every 6 turns
    if (frostbiteCd <= 0 && turnsTaken >= 2) {
        frostbiteCd = 6;
        target.takeDamage(15);
        setLast(ActionKind::Freeze, 15, -1,
                "FROSTBITE! You are frozen and lose your next turn!");
        return;
    }

    setLast(ActionKind::Attack, 15, -1,
            "The Frost Sovereign pierces you with an Ice Lance!");
    target.takeDamage(15);
}

// ---- Final Guardian (floor 9): the final exam ----

FinalGuardian::FinalGuardian(const std::string& name, const Stats& stats,
                             int level, int floorNumber)
    : Boss(name, stats, level, floorNumber) {}

void FinalGuardian::takeTurn(Actor& target) {
    ++turnsTaken;
    if (frostbiteCd > 0) --frostbiteCd;
    if (arrowRainCd > 0) --arrowRainCd;

    // Arrow Rain: damage + 2 turns of poison, every 5 turns
    if (arrowRainCd <= 0 && turnsTaken >= 3) {
        arrowRainCd = 5;
        target.takeDamage(12);
        setLast(ActionKind::PoisonAttack, 12, -1,
                "ARROW RAIN! You are poisoned for 2 turns!");
        return;
    }

    // Frostbite: freeze the player, once every 6 turns
    if (frostbiteCd <= 0 && turnsTaken >= 2) {
        frostbiteCd = 6;
        target.takeDamage(15);
        setLast(ActionKind::Freeze, 15, -1,
                "FROSTBITE! You are frozen and lose your next turn!");
        return;
    }

    if (std::rand() % 3 != 0) {
        setLast(ActionKind::Attack, 20, -1,
                "The Final Guardian slashes you with his greatsword!");
        target.takeDamage(20);
    } else {
        setLast(ActionKind::Attack, 13, -1,
                "The Final Guardian throws a burning skull at you!");
        target.takeDamage(13);
    }
}
