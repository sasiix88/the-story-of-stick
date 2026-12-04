# OOP in The Story of Stick

Companion document to the README: how the four pillars of Object-Oriented Programming are applied in this project, and why.

## 1. Why OOP for this game

A turn-based RPG is a natural fit for object-oriented design: every participant in a battle is an *actor*, every actor shares common data and behavior (stats, taking damage, taking a turn), but each type behaves differently. Instead of one giant file of `if enemy == boss` checks, each character type is a **class**, and the language handles the differences. The result is code that is shorter, easy to extend (a new enemy type is a new JSON entry or a small subclass), and easy to divide between two developers.

## 2. The four pillars, and where they live in our code

### 2.1 Encapsulation — data is protected inside the class

All combat state lives inside classes, exposed only through controlled methods. An `Actor`'s health is modified only via damage functions; enemy stats are loaded from JSON into `Stats` objects rather than being global variables anyone can touch. No part of the game can "cheat" by writing `enemy.hp = 0;` — every change goes through the class's own rules, so the damage formula and progression rules exist in exactly one place.

### 2.2 Abstraction — hide the details, expose the interface

The battle loop is written against the abstract `Actor` interface: "an actor has stats, can take a turn, and can receive damage." The engine never needs to know whether it is controlling a `Player`, an `Enemy`, a `Boss`, or a pet. The data layer is abstracted the same way: enemies and pets are defined in JSON files (`Data/EnemyDataBase.json`, `Data/PetDataBase.json`), so the code works against *data*, not against specific hardcoded monsters. Rebalancing the game does not require touching the engine at all.

### 2.3 Inheritance — shared structure comes from one base class

`Player`, `Enemy`, `Boss`, and `Pets` all inherit from the `Actor` base class. Everything they have in common — name, stats, level, the damage-taking rules — is written once and reused:

```text
Actor (base)
├── Player
├── Enemy
│   └── Boss        (a boss IS an enemy, with stronger behavior)
└── Pets
```

The `Boss : Enemy` relationship models the real-world "is-a": a boss is an enemy with extra mechanics, so it inherits everything enemies have and overrides what differs. When the taking-damage rules change, we change one class, not four.

### 2.4 Polymorphism — same call, different behavior

Every actor type overrides the virtual `takeTurn()` method. The battle engine calls `actor.takeTurn(target)` without knowing or caring what kind of actor it is:

- `Player::takeTurn()` reads the player's chosen action
- `Enemy::takeTurn()` runs the enemy's AI behavior
- `Boss::takeTurn()` overrides `Enemy` again with stronger boss mechanics
- A pet's turn runs its own supporting behavior

The same one line of engine code produces different behavior per type. This is runtime polymorphism through virtual functions, and it is what makes the enemy AI work in this project: each enemy class owns its own brain, and the engine never changes when a new behavior is added.

## 3. How the pillars work together in one battle turn

1. The engine asks an `Actor&` to `takeTurn()` — **abstraction** (the engine does not know the concrete type)
2. The correct override runs: player choice, enemy AI, or boss mechanic — **polymorphism**
3. The action modifies the target only through its public damage/stats interface — **encapsulation**
4. Player, enemy, boss, and pet reuse the shared `Actor` machinery — **inheritance**

One turn exercises all four pillars in one call.

## 4. Design principles beyond the four pillars

| Principle | How we apply it |
| --- | --- |
| Single Responsibility | `Characters/` = actors and their behavior; `Mechanics/` = stats and progression; `Systems/SpawnManager` = per-floor enemy selection; `Data/` = content definitions; `game/` = window, loop, and UI glue. No class tries to do everything. |
| Data-driven design | Enemy and pet definitions live in JSON, not in code: content changes without recompiles, and the game can be rebalanced without touching the engine. |
| Open/Closed | Adding a new enemy variant or behavior extends `Enemy`/data without modifying the battle engine. |
| DRY (Don't Repeat Yourself) | Damage rules live once in the actor machinery; per-floor scaling lives once in progression; stats live once in `Stats`. |

## 5. What we learned (SDOIS reflection)

- Agreeing the class hierarchy before coding let both of us work in parallel on different folders and merge without conflicts.
- Making the game data-driven (JSON) turned balancing from a coding task into an editing task, which saved hours near the deadline.
- Dividing work along system boundaries — one student builds the engine and systems, the other builds the presentation and AI — mirrors how real studios separate engine and gameplay teams.
