# The Story of Stick - Feature Description

## 1. Game overview

A turn-based tower-climb RPG in C++17/SFML. The player picks a class and fights upward through **9 floors**. Each ordinary floor is one battle against an enemy party; **every third floor is a boss** (floors 3, 6, 9). Enemies get stronger as the player climbs. The player wins by defeating the Final Guardian on floor 9.

**Floor plan**

| Floors | Content |
| --- | --- |
| 1-2 | Regular enemies (zone 0) |
| 3 | **Boss 1: Inferno King** |
| 4-5 | Regular enemies (zone 1) |
| 6 | **Boss 2: Frost Sovereign** |
| 7-8 | Regular enemies (zone 2) |
| 9 | **Final Boss: Final Guardian** |

## 2. Player classes and skills

The player picks one of three classes at the start. Each class has its own stats and skill tree; skills unlock by progress through the tower, one after each boss defeated.

| Class | Attack | HP | Defense | Speed | Identity |
| --- | --- | --- | --- | --- | --- |
| Warrior | 8 | 140 | 8 | 4 | Tank: high HP and defense, Shield buffs |
| Mage | 12 | 85 | 3 | 6 | Burst damage and burn effects |
| Archer | 9 | 105 | 5 | 11 | Fast and versatile |

The pet **Ember** accompanies the player and adds +4 attack, folded into a single hit.

**Skill trees** (base skill from the start, one new skill after each boss):

| Class | Base skill | After boss 1 | After boss 2 |
| --- | --- | --- | --- |
| Warrior | Hack and Slash (2x damage) | Shield (+4 defense, 2 turns) | Shield Bash (half damage + stun) |
| Mage | Random Spell I Found On The Ground (2x damage) | Fireball (12 damage + burn) | Healing Spell (25% HP per turn, 2 turns) |
| Archer | Knife Attack (2x damage) | Fire Arrow (damage + burn) | Arrow Rain (AoE damage) |

## 3. Resources and progression

- **Mana:** starts at 20, grows to 25 after boss 1 and 30 after boss 2. Mana regenerates per turn only after the first boss (1/turn, then 2/turn). Every skill costs mana.
- **Potions:** 2 charges to start, 3 after boss 1, 4 after boss 2. A potion heals 70% of max HP (not a full heal).
- **Experience:** a level requires 100 x level^2 XP. Leveling up raises all stats by 1 and refills mana and potion charges.
- **Burn scaling:** burn damage per turn grows from 4 to 8 after boss 2.

## 4. Combat system

- Alternating turns: the player acts, then every enemy in the party acts
- Damage = attack - defense, with a minimum of 1 so a fight can never stall (templated in `Mechanics/CombatMath.h`)
- Status effects shared by players and enemies: **burn** (damage per turn), **stun/freeze** (lose a turn), **poison**, and the **Shield** defense buff
- Win: the enemy party is wiped out, then the player advances to the next floor
- Lose: player HP reaches 0, game over

## 5. Enemy roles and behavior

Enemies come in three roles that mirror the player's classes, so every battle reads like a party fight instead of mindless attacking:

| Role | Behavior |
| --- | --- |
| **Warrior** | Attacks the player every turn |
| **Healer** | Heals the most wounded other ally in its party (3 charges, then 2 turns to regenerate all 3); throws a weak attack only when everyone is at full health |
| **Archer** | Attacks the player, and bandages itself when its HP drops below half (once every 5 turns) |

Enemy attack stats scale with the floor and the zone (zones at floors 1-3, 4-6, 7-9), implemented in `SpawnManager::statsForRole`.

Each floor has a fixed party composition, so difficulty ramps in a controlled way:

| Floor | Enemy party |
| --- | --- |
| 1 | 1 Warrior (easy intro) |
| 2 | 2 Warriors |
| 3 | **Boss: Inferno King** |
| 4 | 1 Warrior + 1 Healer (first sustain fight) |
| 5 | 2 Warriors + 1 Healer (kill the healer first) |
| 6 | **Boss: Frost Sovereign** |
| 7 | 1 Warrior + 1 Archer |
| 8 | 1 Warrior + 1 Archer + 1 Healer |
| 9 | **Boss: The Final Guardian** |

## 6. Bosses

| Boss | HP | Mechanics |
| --- | --- | --- |
| **Inferno King** (floor 3) | 150 | Heavy Smash and burning skull throw; enrages below 30% HP and only Smashes from then on |
| **Frost Sovereign** (floor 6) | 200 | Ice Lance (18); Frostbite (18 damage + freeze, the player loses their next turn) every 6 turns; one-time Glacial Mend (+35% heal) below 25% HP |
| **Final Guardian** (floor 9) | 260 | Slash (24), burning skull (16), Arrow Rain (15 + poison 4/turn for 2 turns) every 5 turns, and Frostbite (18) |

## 7. Graphics (SFML)

- Distinct sprites for the player, each enemy tier, and the three bosses
- Health bars for the player and every enemy, updated live
- Damage numbers appearing on hit
- Floor transition screen showing the current floor number
- Title screen, victory screen, and game-over screen
- Clear UI buttons for the action menu (attack / skills / potion)

## 8. Unit tests

The core mechanics are covered by unit tests in `tests/` (23 tests): stats, the templated combat helpers, damage and defense math, burn and stun, player resources (mana, potions, shield, leveling, skill unlocks), enemy AI decisions, and boss mechanics. They build as a standalone executable registered with CTest:

```bash
ctest --test-dir build
```

## 9. Out of scope for this submission

To keep the project deliverable in the available time, the following are consciously excluded: story cutscenes, dialogue, save/load system, and an overworld map. The game is a pure combat climb - every screen exists to support a battle.
