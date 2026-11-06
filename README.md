# The Story Of Stick

## Description

**The Story of Stick** is a turn-based, console role-playing game written in **C++**, developed as a group project for the university subject **SDOIS** (Software Design of Intelligent Systems).

The hero of the game is a stickman who lives in a flat, two-dimensional world. But he has a dream: to break out of the 2D plane and become a **3D being**. To achieve the transformation, he must fight his way through the guardians of Flatland in classic turn-based combat: each turn, the player chooses an action — **attack** or **defend** — while the enemy responds with its own behavior. Battles are decided by character stats, damage formulas with random variance, critical hits, and tactical use of defending.

## SDOIS

**SDOIS** stands for *Software Design of Intelligent Systems*. The course covers three things, and this project is built to demonstrate all of them:

1. **C++** — implementation language of the game engine
2. **OOP** — the architecture is class-based: an abstract `Character` base class with derived player and enemy classes
3. **Teamwork** — planned, divided, and tracked work between two students

## Us

We are a group of two students:


| Student   | Name   |
| --------- | ------ |
| Student A | Salama |
| Student B | Badee  |


## Project Structure

As a course requirement, we divided our tasks. The split follows the abstraction boundaries of the architecture, so both of us can code in parallel without conflicts.

### Student A — Salama


| Task                         | Details                                                                                       |
| ---------------------------- | --------------------------------------------------------------------------------------------- |
| Game design documents        | v0.1 feature doc, full Feature Description Doc (v1.0), story and cutscene texts               |
| Character &amp; world design | Stats, damage/crit/defend formulas, enemy behavior design, balance tables                     |
| UML class diagram            | Class structure, inheritance and relationships (Character, PlayerStick, FlatGuard, SharpLine) |
| `PlayerStick` class          | C++ implementation of the player character and its two moves                                  |
| ASCII art &amp; screens      | Stickman frames, title, win/lose screens, health bars                                         |


### Student B — Badee


| Task                         | Details                                                                                 |
| ---------------------------- | --------------------------------------------------------------------------------------- |
| `Character` base class       | Private stats, getters, `takeDamage()`, `isAlive()`                                     |
| Enemy classes                | `FlatGuard` and `SharpLine`, derived from `Character`, each overriding `chooseAction()` |
| Battle engine (`Game`)       | Turn system, state machine (title → battle → win/lose), encounter sequence              |
| Input handling               | Action menu, input validation (never crashes on bad input)                              |
| Repository &amp; integration | GitHub workflow, build setup, merging and playtesting                                   |


### Shared


| Task                          | Details                                                |
| ----------------------------- | ------------------------------------------------------ |
| Integration &amp; playtesting | Merge both halves, full playthroughs, bug fixes        |
| Code reviews                  | Each part reviewed by the other student before merging |
| Demo &amp; documentation      | Final presentation for SDOIS                           |

| Cutscenes / dialogue | Intro, ending "transformation to 3D" scene |
