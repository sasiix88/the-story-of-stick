# The Story Of Stick

## Description

**The Story of Stick** is a turn-based role-playing game written in **C++17** with the **SFML 3** graphics library, developed as a group project for the university subject **SDOIS** (Software Design of Intelligent Systems).

The player picks a class (Warrior, Mage, or Archer) and climbs a tower of **9 floors** in turn-based combat. Each floor is a battle against an enemy party; every third floor is a **boss fight** (floors 3, 6, and 9). Defeating a boss permanently upgrades the player: a new skill, a larger mana pool, and stronger potions. The player wins by defeating the Final Guardian on floor 9.

The project demonstrates the requirements of the course practical:

1. **C++** - modern C++17, built with CMake, using the STL and C++ templates as part of the architecture
2. **OOP** - an `Actor` base class with derived `Player`, `Enemy` (Warrior/Healer/Archer) and `Boss` classes; all enemy AI lives in `takeTurn()` overrides, so the game never branches on concrete types
3. **Teamwork** - a clear two-person split, GitHub-based workflow with pull requests, and shared documentation

### Core features

- Turn-based battles against enemy parties, decided by stats, skills, and tactics
- Three player classes with distinct stats and their own skill trees
- 9-floor progression with bosses on floors 3, 6, and 9
- A boss-gated progression system: skills, mana, and potions upgrade after each boss
- Status effects shared by both sides: burn, stun/freeze, poison, and the Shield defense buff
- Enemy AI with per-role behavior (Warrior, Healer, Archer) and distinct boss mechanics
- Graphics with SFML: windowed UI, sprites, health bars, and feedback effects
- Unit tests for the core mechanics, runnable independently of the game (CTest)

## SDOIS

**SDOIS** stands for *Software Design of Intelligent Systems*. The course covers:

1. **C++** - the implementation language of the whole engine
2. **OOP** - class-based architecture (see `docs/OOP.md` for how each pillar is applied)
3. **Teamwork** - divided, tracked work between two students

## Us

We are a group of two students:

| Student | Name |
| --- | --- |
| Student A | Salama |
| Student B | Badee |

## Project Structure

As a course requirement, we divided our tasks. Badee built the initial engine, build system, and early demo; Salama owns the OOP refactor, the skill and balance systems, the enemy AI, and the documentation.

### Student B - Badee (engine & systems)

| Task | Details |
| --- | --- |
| Core class hierarchy | Abstract `Actor` base class; derived `Player`, `Enemy`, `Boss`, `Pets` with polymorphic `takeTurn()` |
| Combat engine | Turn system, damage calculation, health and win/lose handling |
| Progression system | Leveling, floor-by-floor scaling of enemy stats (`Mechanics/`) |
| Data-driven design | Enemy and pet definitions in JSON (`Data/`), variant system |
| Spawn manager | Selects and spawns the right enemy party per floor (`Systems/`) |
| Build system & repo | CMake + SFML 3 setup, GitHub workflow |

### Student A - Salama (architecture, AI, balance & docs)

| Task | Details |
| --- | --- |
| OOP refactor | Shared status effects (burn, stun) in `Actor`; virtual `effectiveDefense()`; all AI moved into `takeTurn()` overrides |
| Skill system | Per-class skill trees unlocked by boss progress, mana costs and cooldowns |
| Balance | Boss-gated resources (mana 20/25/30, regen, 2/3/4 potion charges), zone-scaled enemy stats, boss mechanics |
| Enemy AI | Per-role behavior: Warrior attacks, Healer heals the most wounded ally, Archer bandages itself when hurt |
| Boss mechanics | Inferno King enrage, Frost Sovereign freeze cycle, Final Guardian poison rain |
| Templates & tests | `Mechanics/CombatMath.h` templated combat helpers; unit test suite in `tests/` |
| Documentation | README, feature description doc, OOP companion doc, task tracking |

### Shared

| Task | Details |
| --- | --- |
| Integration & playtesting | Full playthroughs of all 9 floors, balance fixes, bug hunting |
| Submission | Final demo and presentation for SDOIS |

## Building and Running

Requirements: CMake >= 3.28, a C++17 compiler, and internet access on first build (SFML 3 is fetched automatically).

```bash
cmake -B build
cmake --build build
./build/TheStoryOfStick
```

## Running the unit tests

The unit tests build as a separate executable, registered with CTest, so they run independently of the game:

```bash
cmake -B build
cmake --build build
ctest --test-dir build
```

## How to play

1. Pick a class on the title screen: **Warrior** (high HP and defense), **Mage** (high attack), or **Archer** (fast).
2. On your turn: attack, use a skill (costs mana), or drink a potion (limited charges, heals 70% of max HP).
3. Enemies act on their turns according to their role; bosses have their own mechanics.
4. Clear all 9 floors. Each defeated boss grants a new skill, more mana, and more potion charges.

## Repository layout

```text
Characters/   # Actor base class, Player, Enemy, bosses, Pets
Mechanics/    # Stats, progression, templated combat helpers (CombatMath.h)
Systems/      # SpawnManager: per-floor enemy party selection
Data/         # EnemyDataBase.json, PetDataBase.json, variant data
game/         # main.cpp, game loop, window/UI glue code
tests/        # Unit tests (TestRunner.h, unit_tests.cpp) + CTest target
docs/         # OOP.md, feature description
```
