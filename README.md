# The Story Of Stick

## Description

**The Story of Stick** is a turn-based role-playing game written in **C++17** with the **SFML 3** graphics library, developed as a group project for the university subject **SDOIS** (Software Design of Intelligent Systems).

The player climbs a tower of **9 floors** in turn-based combat. Each floor is a battle against an enemy; every third floor is a **boss fight** (floors 3, 6, and 9). The player attacks, defends, and uses pets to survive, while stats and progression scale the difficulty floor by floor. Enemies follow distinct AI behavior patterns — from relentless attackers to wounded enemies that flee — and bosses have their own combat mechanics.

The project demonstrates the three pillars of SDOIS:

1. **C++** — modern C++17, built with CMake, with enemy and pet stat definitions kept in the Data folder as the balancing reference
2. **OOP** — an abstract `Actor` base class with derived `Player`, `Enemy`, `Boss`, and `Pets` classes; polymorphic turn handling; encapsulated stats; data-driven enemy variants
3. **Teamwork** — a clear two-person split, GitHub-based workflow, and shared documentation

### Core features

- Turn-based battles: player turn → enemy turn, decided by stats, damage variance, and tactics
- 9-floor progression: 2 floors → boss, repeated three times, with rising difficulty
- Enemy tiers whose stats scale floor by floor (balancing values documented in the Data folder)
- Pets that fight alongside the player
- Graphics with SFML: windowed UI, sprites, health bars, and animations
- Enemy AI with per-enemy behavior patterns and distinct boss mechanics

## SDOIS

**SDOIS** stands for *Software Design of Intelligent Systems*. The course covers:

1. **C++** — the implementation language of the whole engine
2. **OOP** — class-based architecture (see `docs/OOP.md` for how each pillar is applied)
3. **Teamwork** — divided, tracked work between two students

## Us

We are a group of two students:

| Student | Name |
| --- | --- |
| Student A | Salama |
| Student B | Badee |

## Project Structure

As a course requirement, we divided our tasks. Badee built the complete engine and game systems; Salama owns the presentation layer, the enemy intelligence, and the documentation.

### Student B — Badee (engine & systems)

| Task | Details |
| --- | --- |
| Core class hierarchy | Abstract `Actor` base class; derived `Player`, `Enemy`, `Boss`, `Pets` with polymorphic `takeTurn()` |
| Combat engine | Turn system, damage calculation, health and win/lose handling |
| Progression system | Leveling, floor-by-floor scaling of enemy stats (`Mechanics/`) |
| Data-driven design | Enemy and pet definitions in JSON (`Data/`), variant system |
| Spawn manager | Selects and spawns the right enemies per floor (`Systems/`) |
| Build system & repo | CMake + SFML 3 setup, GitHub workflow |

### Student A — Salama (presentation, AI & docs)

| Task | Details |
| --- | --- |
| Graphics | SFML sprites for player, enemies, and bosses; attack/hit animations; health bars; floor and battle screens |
| Enemy AI | Per-enemy behavior patterns (aggressive, cautious, fleeing at low HP) instead of mindless attacking |
| Boss mechanics | Distinct boss fight behaviors: telegraphed heavy attacks and defensive phases |
| UI polish | Menus, buttons, damage indicators, feedback effects |
| Documentation | README, feature description doc, OOP companion doc, task tracking |

### Shared

| Task | Details |
| --- | --- |
| Integration & playtesting | Full playthroughs of all 9 floors, balance fixes, bug hunting |
| Submission | Final demo and presentation for SDOIS |

## Building and Running

Requirements: CMake ≥ 3.28, a C++17 compiler, and internet access on first build (SFML 3 is fetched automatically).

```bash
cmake -B build
cmake --build build
./build/TheStoryOfStick
```

## Repository layout

```text
Characters/   # Actor base class, Player, Enemy, Boss, Pets
Mechanics/    # Stats, progression, stat sheets
Systems/      # SpawnManager: per-floor enemy selection
Data/         # EnemyDataBase.json, PetDataBase.json, variant data
game/         # main.cpp, game loop, window/UI glue code
docs/         # OOP.md, feature description
```