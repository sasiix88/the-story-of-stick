# The Story of Stick — Feature Description

## 1. Game overview

A turn-based tower-climb RPG in C++17/SFML. The player fights upward through **9 floors**. Each ordinary floor is one battle; **every third floor is a boss** (floors 3, 6, 9). Enemies get stronger as the player climbs. The player wins by defeating the final boss on floor 9.

**Floor plan**

| Floors | Content |
| --- | --- |
| 1–2 | Regular enemies (weak tier) |
| 3 | **Boss 1** |
| 4–5 | Regular enemies (mid tier) |
| 6 | **Boss 2** |
| 7–8 | Regular enemies (high tier) |
| 9 | **Final Boss** |

## 2. Combat system (implemented — Badee)

- Alternating turns: player acts, then the enemy acts
- Damage from attack power vs. defense, with variance and critical hits
- Defend action reduces incoming damage until the next turn
- Win: enemy HP reaches 0 → advance to the next floor
- Lose: player HP reaches 0 → game over screen
- Bosses are flagged in the data and get their own stronger turn behavior

## 3. Progression & data (implemented — Badee)

- Player level and stats grow across floors (`Mechanics/Progression`)
- Enemy stats scale per floor (balancing reference: `Data/EnemyDataBase.json`)
- Enemies are picked per floor by the `SpawnManager`
- Pets fight alongside the player (balancing reference: `Data/PetDataBase.json`)
- Enemy and pet stat tables are documented in `Data/` as the balancing reference for the values implemented in the spawn system

## 4. Enemy roles and behavior (Salama)

Enemies come in three roles that mirror the player's classes, so every battle reads like a party fight instead of mindless attacking:

| Role | Behavior |
| --- | --- |
| **Warrior** | Attacks the player every turn |
| **Healer** | Heals the most wounded ally in its party each turn (never itself); throws a weak attack only when everyone is at full health |
| **Archer** | Attacks the player, and bandages itself when its HP drops below half |
| **Boss** (floors 3, 6, 9) | Heavy attack; each boss has its own look and color |

Each floor has a fixed party composition, so difficulty ramps in a controlled way:

| Floor | Enemy party |
| --- | --- |
| 1 | 1 Warrior (easy intro) |
| 2 | 2 Warriors |
| 3 | **Boss: Inferno King** |
| 4 | 1 Warrior + 1 Healer (first sustain fight) |
| 5 | 1 Warrior + 2 Healers (kill the healers first) |
| 6 | **Boss: Frost Sovereign** |
| 7 | 1 Warrior + 1 Archer |
| 8 | 1 Warrior + 1 Archer + 1 Healer |
| 9 | **Boss: The Final Guardian** |

## 5. Graphics (Salama — SFML)

- Distinct sprites for the player, each enemy tier, and the three bosses
- Animations: idle, attack, hit/flinch, defeat
- Health bars for player and enemy, updated live
- Damage numbers appearing on hit
- Floor transition screen showing current floor number
- Title screen, victory screen, and game-over screen with restart option
- Clear UI buttons for the action menu (attack / defend / pet)

## 6. Out of scope for this submission

To keep the project deliverable in the available time, the following are consciously excluded: story cutscenes, dialogue, save/load system, and an overworld map. The game is a pure combat climb — every screen exists to support a battle.
