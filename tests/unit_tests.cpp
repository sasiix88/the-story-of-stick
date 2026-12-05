#include "TestRunner.h"

#include "../Characters/Actor.h"
#include "../Characters/Player.h"
#include "../Characters/Enemy.h"
#include "../Mechanics/Stats.h"
#include "../Mechanics/CombatMath.h"

#include <memory>
#include <vector>

// ---------------- Stats ----------------

TEST(stats_store_attack_hp_defense_speed) {
    Stats s(8, 140, 8, 4);
    EXPECT_EQ(s.getAttackPower(), 8);
    EXPECT_EQ(s.getMaxHP(), 140);
    EXPECT_EQ(s.getDefense(), 8);
    EXPECT_EQ(s.getSpeed(), 4);
}

TEST(stats_increaseAll_raises_every_stat) {
    Stats s(8, 140, 8, 4);
    s.increaseAll(1);
    EXPECT_EQ(s.getAttackPower(), 9);
    EXPECT_EQ(s.getMaxHP(), 141);
    EXPECT_EQ(s.getDefense(), 9);
    EXPECT_EQ(s.getSpeed(), 5);
}

// ---------------- CombatMath templates ----------------

TEST(combat_clamp_keeps_value_in_range) {
    EXPECT_EQ(combat::clamp(5, 1, 3), 3);
    EXPECT_EQ(combat::clamp(0, 1, 3), 1);
    EXPECT_EQ(combat::clamp(2, 1, 3), 2);
}

TEST(combat_damage_after_defense_has_minimum_one) {
    EXPECT_EQ(combat::damageAfterDefense(12, 5), 7);
    EXPECT_EQ(combat::damageAfterDefense(3, 10), 1);
    EXPECT_EQ(combat::damageAfterDefense(5, 0), 5);
}

// ---------------- Actor: damage and health ----------------

TEST(actor_take_damage_subtracts_defense) {
    Actor a("Dummy", Stats(10, 100, 5, 2));
    a.takeDamage(12);
    EXPECT_EQ(a.getCurrentHP(), 93);
    EXPECT_EQ(a.getLastDamageTaken(), 7);
}

TEST(actor_take_damage_never_drops_below_one) {
    Actor a("Dummy", Stats(10, 100, 5, 2));
    a.takeDamage(3);
    EXPECT_EQ(a.getLastDamageTaken(), 1);
    EXPECT_EQ(a.getCurrentHP(), 99);
}

TEST(actor_lethal_damage_kills_but_not_below_zero) {
    Actor a("Dummy", Stats(10, 100, 5, 2));
    a.takeDamage(1000);
    EXPECT_EQ(a.getCurrentHP(), 0);
    EXPECT_FALSE(a.isAlive());
}

TEST(actor_restore_health_refills_to_max) {
    Actor a("Dummy", Stats(10, 100, 5, 2));
    a.takeDamage(30);
    a.restoreHealth();
    EXPECT_EQ(a.getCurrentHP(), 100);
    EXPECT_TRUE(a.isAlive());
}

TEST(actor_set_current_hp_is_clamped) {
    Actor a("Dummy", Stats(10, 100, 5, 2));
    a.setCurrentHP(999);
    EXPECT_EQ(a.getCurrentHP(), 100);
    a.setCurrentHP(-5);
    EXPECT_EQ(a.getCurrentHP(), 0);
}

// ---------------- Actor: burn ----------------

TEST(actor_burn_ticks_then_expires) {
    Actor a("Dummy", Stats(10, 100, 5, 2));
    a.applyBurn(2, 4);
    EXPECT_TRUE(a.isBurning());
    EXPECT_EQ(a.getBurnDamage(), 4);

    EXPECT_TRUE(a.tickBurn());
    EXPECT_EQ(a.getCurrentHP(), 96);
    EXPECT_TRUE(a.tickBurn());
    EXPECT_EQ(a.getCurrentHP(), 92);
    EXPECT_FALSE(a.isBurning());

    EXPECT_FALSE(a.tickBurn());          // expired: no more damage
    EXPECT_EQ(a.getCurrentHP(), 92);
}

// ---------------- Actor: stun ----------------

TEST(actor_stun_blocks_one_turn_then_clears) {
    Actor a("Dummy", Stats(10, 100, 5, 2));
    a.applyStun(1);
    EXPECT_TRUE(a.isStunned());
    a.consumeStun();
    EXPECT_FALSE(a.isStunned());
}

// ---------------- Player: mana, potions, progression ----------------

TEST(player_mana_spending_respects_balance) {
    Player p("Hero", "Warrior", Stats(8, 140, 8, 4));
    EXPECT_EQ(p.getMana(), 20);
    EXPECT_TRUE(p.spendMana(5));
    EXPECT_EQ(p.getMana(), 15);
    EXPECT_FALSE(p.spendMana(100));     // not enough: refused
    EXPECT_EQ(p.getMana(), 15);
}

TEST(player_resources_scale_with_bosses_defeated) {
    Player p("Hero", "Mage", Stats(12, 85, 3, 6));
    EXPECT_EQ(p.getMaxMana(), 20);       // no boss defeated yet

    p.setFloor(4);                       // boss 1 defeated
    EXPECT_EQ(p.getMaxMana(), 25);
    EXPECT_EQ(p.manaRegenPerTurn(), 1);
    p.refillHealCharges();
    EXPECT_EQ(p.getHealCharges(), 3);

    p.setFloor(7);                       // boss 2 defeated
    EXPECT_EQ(p.getMaxMana(), 30);
    EXPECT_EQ(p.manaRegenPerTurn(), 2);
    p.refillHealCharges();
    EXPECT_EQ(p.getHealCharges(), 4);
}

TEST(player_mana_regens_per_turn_after_first_boss) {
    Player p("Hero", "Mage", Stats(12, 85, 3, 6));
    p.setFloor(4);
    p.restoreMana();                     // 25
    p.spendMana(15);                     // 10
    p.tickPlayerTurn();
    EXPECT_EQ(p.getMana(), 11);          // +1 regen per turn
}

TEST(player_potion_heals_70_percent_of_max) {
    Player p("Hero", "Warrior", Stats(8, 140, 8, 4));
    p.setCurrentHP(30);
    p.drinkPotion();
    EXPECT_EQ(p.getCurrentHP(), 128);   // 30 + 98 (70% of 140)
}

TEST(player_shield_buffs_defense_then_goes_on_cooldown) {
    Player p("Hero", "Warrior", Stats(8, 140, 8, 4));
    p.restoreMana();
    EXPECT_TRUE(p.activateShield());
    EXPECT_EQ(p.getMana(), 16);         // costs 4 mana
    EXPECT_EQ(p.getShieldTurns(), 2);
    EXPECT_EQ(p.effectiveDefense(), 12); // 8 base + 4 shield

    p.takeDamage(20);                    // 20 - 12 = 8
    EXPECT_EQ(p.getLastDamageTaken(), 8);

    p.tickPlayerTurn();                  // shield 2 -> 1
    EXPECT_EQ(p.getShieldTurns(), 1);
    p.tickPlayerTurn();                  // shield expires, cooldown starts
    EXPECT_EQ(p.getShieldTurns(), 0);
    EXPECT_FALSE(p.activateShield());    // on cooldown
    p.tickPlayerTurn();                  // cooldown over
    EXPECT_TRUE(p.activateShield());
}

TEST(player_experience_levels_up_at_100_times_level_squared) {
    Player p("Hero", "Archer", Stats(9, 105, 5, 11));
    p.gainExperience(100);               // level 1 needs 100
    EXPECT_EQ(p.getLevel(), 2);
    EXPECT_EQ(p.getExperience(), 0);
    EXPECT_EQ(p.getMaxHP(), 106);       // +1 to all stats on level up
}

TEST(player_skills_unlock_by_floor) {
    Player p("Hero", "Warrior", Stats(8, 140, 8, 4));
    EXPECT_EQ(p.getUnlockedSkills().size(), 1);
    p.setFloor(4);                       // after boss 1
    EXPECT_EQ(p.getUnlockedSkills().size(), 2);
    p.setFloor(7);                       // after boss 2
    EXPECT_EQ(p.getUnlockedSkills().size(), 3);
    EXPECT_TRUE(p.getUnlockedSkills()[2] == "Shield Bash");
}

// ---------------- Enemy AI ----------------

TEST(enemy_warrior_attacks_the_player) {
    Warrior w("Grunt", Stats(6, 40, 2, 3), 1, 1);
    Player p("Hero", "Warrior", Stats(8, 140, 8, 4));
    w.takeTurn(p);
    EXPECT_TRUE(w.getLastKind() == Enemy::ActionKind::Attack);
    EXPECT_EQ(w.getLastValue(), 6);
    EXPECT_EQ(p.getLastDamageTaken(), 1);   // 6 attack vs 8 defense
}

TEST(enemy_healer_heals_the_most_wounded_ally) {
    std::vector<std::unique_ptr<Enemy>> party;
    party.push_back(std::make_unique<Healer>("Medic", Stats(4, 35, 2, 3), 1, 1));
    party.push_back(std::make_unique<Warrior>("Grunt", Stats(6, 40, 2, 3), 1, 1));
    for (auto& e : party) e->setParty(&party);

    party[1]->setCurrentHP(10);            // Grunt badly hurt: 10/40
    Player p("Hero", "Warrior", Stats(8, 140, 8, 4));
    const int hpBefore = p.getCurrentHP();

    party[0]->takeTurn(p);                  // Medic's turn

    EXPECT_TRUE(party[0]->getLastKind() == Enemy::ActionKind::HealAlly);
    EXPECT_EQ(party[0]->getLastTargetIndex(), 1);
    EXPECT_EQ(party[1]->getCurrentHP(), 20);   // +10 (8 + 2 * floor)
    EXPECT_EQ(p.getCurrentHP(), hpBefore);     // player untouched
}

TEST(enemy_healer_attacks_when_nothing_to_heal) {
    std::vector<std::unique_ptr<Enemy>> party;
    party.push_back(std::make_unique<Healer>("Medic", Stats(4, 35, 2, 3), 1, 1));
    party.push_back(std::make_unique<Warrior>("Grunt", Stats(6, 40, 2, 3), 1, 1));
    for (auto& e : party) e->setParty(&party);
    // everyone at full health: nothing to heal

    Player p("Hero", "Warrior", Stats(8, 140, 8, 4));
    party[0]->takeTurn(p);
    EXPECT_TRUE(party[0]->getLastKind() == Enemy::ActionKind::Attack);
}

TEST(enemy_archer_bandages_when_badly_wounded) {
    Archer a("Sniper", Stats(5, 30, 1, 4), 1, 2);
    a.setCurrentHP(5);                     // below half of 30
    Player p("Hero", "Warrior", Stats(8, 140, 8, 4));
    const int hpBefore = p.getCurrentHP();

    a.takeTurn(p);

    EXPECT_TRUE(a.getLastKind() == Enemy::ActionKind::HealSelf);
    EXPECT_EQ(a.getCurrentHP(), 17);       // 5 + (8 + 2 * 2)
    EXPECT_EQ(p.getCurrentHP(), hpBefore);
}

TEST(enemy_archer_attacks_when_healthy) {
    Archer a("Sniper", Stats(5, 30, 1, 4), 1, 2);
    Player p("Hero", "Warrior", Stats(8, 140, 8, 4));
    a.takeTurn(p);
    EXPECT_TRUE(a.getLastKind() == Enemy::ActionKind::Attack);
    EXPECT_EQ(p.getLastDamageTaken(), 1);  // 5 attack vs 8 defense
}

// ---------------- Bosses ----------------

TEST(boss_frost_sovereign_freezes_on_second_turn) {
    FrostSovereign f("Frost", Stats(15, 200, 5, 4), 5, 6);
    Actor t("Target", Stats(1, 100, 0, 1));

    f.takeTurn(t);                         // turn 1: Ice Lance
    EXPECT_TRUE(f.getLastKind() == Enemy::ActionKind::Attack);
    EXPECT_EQ(t.getCurrentHP(), 82);       // 100 - 18

    f.takeTurn(t);                         // turn 2: Frostbite
    EXPECT_TRUE(f.getLastKind() == Enemy::ActionKind::Freeze);
    EXPECT_EQ(t.getCurrentHP(), 64);        // 82 - 18
}

TEST(boss_inferno_king_enrages_below_30_percent) {
    InfernoKing ik("Inferno", Stats(14, 150, 6, 3), 3, 3);
    Actor t("Target", Stats(1, 100, 0, 1));

    ik.setCurrentHP(44);                   // just below 30% of 150
    ik.takeTurn(t);
    EXPECT_TRUE(ik.getLastKind() == Enemy::ActionKind::Enrage);
    EXPECT_EQ(t.getCurrentHP(), 100);      // no damage on the enrage turn

    ik.takeTurn(t);                        // enraged: SMASH for 16
    EXPECT_TRUE(ik.getLastKind() == Enemy::ActionKind::Attack);
    EXPECT_EQ(t.getCurrentHP(), 84);
}

// ---------------- Polymorphism ----------------

TEST(enemies_are_polymorphic_through_the_base_pointer) {
    std::vector<std::unique_ptr<Enemy>> party;
    party.push_back(std::make_unique<Warrior>("Grunt", Stats(6, 40, 2, 3), 1, 1));
    party.push_back(std::make_unique<Healer>("Medic", Stats(4, 35, 2, 3), 1, 1));
    party.push_back(std::make_unique<Archer>("Sniper", Stats(5, 30, 1, 4), 1, 2));
    for (auto& e : party) e->setParty(&party);

    Player p("Hero", "Warrior", Stats(8, 140, 8, 4));
    for (auto& e : party) {
        e->takeTurn(p);                    // full-HP party: everyone attacks
        EXPECT_TRUE(e->getLastKind() == Enemy::ActionKind::Attack);
    }
    EXPECT_TRUE(p.getCurrentHP() < 140);   // the player was actually hit
}

int main() {
    return TestSuite::instance().run();
}
