#pragma once

#include "Actor.h"
#include <memory>
#include <string>
#include <vector>

class Enemy : public Actor {
public:
    // What this enemy does in battle (used for rendering and battle flow)
    enum class Role { Warrior, Healer, Archer, Boss };

    // What an enemy decided to do on its turn.
    // The enemy ACTS inside takeTurn(); the battle loop only presents the result.
    enum class ActionKind {
        Attack,        // damaged the player
        HealAlly,      // healed another enemy (value = HP restored, targetIndex = ally)
        HealSelf,      // healed itself (value = HP restored)
        Freeze,        // froze the player: they lose their next turn
        PoisonAttack,  // damaged the player and poisoned them for 2 turns
        Enrage         // no action, just a message (boss got angry)
    };

private:
    bool boss;
    int floorNumber;
    Role role;

    // Result of the last takeTurn() call, read by the battle loop
    ActionKind lastKind = ActionKind::Attack;
    int lastValue = 0;
    int lastTargetIndex = -1;
    std::string lastText;

protected:
    // Party access for supporters (healers). Set by the Game after spawning.
    std::vector<std::unique_ptr<Enemy>>* party = nullptr;

    void setLast(ActionKind kind, int value, int targetIndex,
                 const std::string& text);

public:
    Enemy(const std::string& name,
          const Stats& stats,
          int level,
          int floorNumber,
          bool boss = false,
          Role role = Role::Warrior);
    ~Enemy() override = default;

    bool isBoss() const;
    int getFloorNumber() const;
    Role getRole() const;

    void setParty(std::vector<std::unique_ptr<Enemy>>* p);

    ActionKind getLastKind() const;
    int getLastValue() const;
    int getLastTargetIndex() const;
    const std::string& getLastText() const;

    void takeTurn(Actor& target) override;
};

// ---------------- Regular enemies: one class per role ----------------

class Warrior : public Enemy {
public:
    Warrior(const std::string& name, const Stats& stats,
            int level, int floorNumber);
    void takeTurn(Actor& target) override;
};

class Healer : public Enemy {
public:
    Healer(const std::string& name, const Stats& stats,
           int level, int floorNumber);
    void takeTurn(Actor& target) override;

private:
    // Limited support: 3 heals, then 2 turns to regenerate all 3
    int healCharges = 3;
    int regenTurns = 0;
};

class Archer : public Enemy {
public:
    Archer(const std::string& name, const Stats& stats,
           int level, int floorNumber);
    void takeTurn(Actor& target) override;

private:
    // Limited self-bandage: once every 5 turns
    int healCooldown = 0;
};

// ---------------- Bosses ----------------

// Shared boss state: turn counter and skill cooldowns
class Boss : public Enemy {
protected:
    int turnsTaken = 0;
    int frostbiteCd = 0;    // turns until Frostbite is available again
    int arrowRainCd = 0;     // turns until Arrow Rain is available again
    bool mendUsed = false;   // one-time self heal already used
    bool enraged = false;

public:
    Boss(const std::string& name, const Stats& stats,
         int level, int floorNumber);
};

// Floor 3: the stupid angry one. Smash and burning skull throw, enrages low.
class InfernoKing : public Boss {
public:
    InfernoKing(const std::string& name, const Stats& stats,
                int level, int floorNumber);
    void takeTurn(Actor& target) override;
};

// Floor 6: the calculating mage. Ice Lance, Frostbite, one-time Glacial Mend.
class FrostSovereign : public Boss {
public:
    FrostSovereign(const std::string& name, const Stats& stats,
                   int level, int floorNumber);
    void takeTurn(Actor& target) override;
};

// Floor 9: the final exam. Slash, throw, Arrow Rain poison, Frostbite.
class FinalGuardian : public Boss {
public:
    FinalGuardian(const std::string& name, const Stats& stats,
                  int level, int floorNumber);
    void takeTurn(Actor& target) override;
};
