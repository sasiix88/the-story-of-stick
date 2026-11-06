# The Story of Stick — Minimal Version

**Team:** Salama (Student A) &amp; Badee (Student B)  
**Purpose:** A working, demonstrable demo of the core game loop — the smallest version that proves the concept. All extra features go in the full Feature Description Doc (v1.0) and are explicitly out of scope here.

---

## 1. What the minimal version IS

A playable, console-based, turn-based battle demo: the stickman fights through **one level** against **two basic enemy types** using **two moves**. It shows a working game loop with real OOP structure, not a polished game.

---

## 2. Features IN scope

### 2.1 Core battle loop

- Player vs. enemy, **alternating turns**: player acts, then enemy acts
- Turn order is always player-first (no speed system)
- Battle ends when enemy HP = 0 (win) or player HP = 0 (lose)

### 2.2 Character

- **One base class** `Character` with: `name`, `hp`, `attackPower`, `defense`
- Methods: `takeDamage(int)`, `isAlive()`, `printStats()`

### 2.3 Two player moves


| Move       | Effect                                                                |
| ---------- | --------------------------------------------------------------------- |
| **Attack** | Deal `attackPower ± 10%` random variance, 15% crit chance (×2 damage) |
| **Defend** | Halve incoming damage until your next turn                            |


### 2.4 Two basic enemies


| Enemy       | HP  | Attack | Behavior                    |
| ----------- | --- | ------ | --------------------------- |
| `FlatGuard` | 20  | 4      | Always attacks              |
| `SharpLine` | 15  | 6      | Attacks; flees if HP &lt; 5 |


- Both are **derived from `Character`** with an overridden `chooseAction()` — this is the inheritance/polymorphism demo.

### 2.5 One level

- A fixed sequence of **2 encounters**: `FlatGuard`, then `SharpLine`
- No map, no movement, no exploration — encounters happen in order

### 2.6 Minimal UI (ASCII)

- Title screen: game name + "press Enter to start"
- Simple stickman ASCII art: **one static frame** for idle, **one** for attack (printed on attack)
- HP bars like `[HP: ██████----]`
- Turn log: one line per action ("Stickman attacks FlatGuard for 5 damage!")
- Win screen and lose screen ("Try again") — placeholder text only
- Player heals to full between the two encounters (keeps balance trivial)

### 2.7 Input

- Menu `1) Attack  2) Defend` — read a number, loop until valid input
- Never crashes on letters/negative numbers

### 2.8 Technical requirements

- Three source files: `Character.cpp`, `Game.cpp`, `main.cpp` + one header `Character.h`
- Runs in any terminal (Windows/Linux), no external libraries

---

## 3. Task split

### Salama (Student A)

- [ ] Write this feature doc + the v1.0 Feature Description Doc
- [ ] Design the two enemies' stats &amp; the damage/crit/defend formulas
- [ ] UML for v0.1 (only 4 classes: `Character`, `PlayerStick`, `FlatGuard`, `SharpLine`)
- [ ] ASCII art: 2 stickman frames, title/win/lose screens text
- [ ] Write `PlayerStick` class (derived from `Character`, holds Attack/Defend moves)

### Badee (Student B)

- [ ] `Character` base class (private attributes, getters, `takeDamage`, `isAlive`)
- [ ] `FlatGuard` + `SharpLine` derived classes with overridden `chooseAction()`
- [ ] `Game.cpp`: battle loop, turn order, win/lose detection, encounter sequence
- [ ] Input menu + validation
- [ ] Repo: single branch workflow OK for v0.1, `main` + README

### Shared

- [ ] Integration day: merge both halves, playtest 3 full runs, fix bugs

---

## 4. Acceptance criteria
1. Compiles and runs with the command in §2.8, no warnings
2. Full playthrough possible: title → battle 1 → battle 2 → win screen
3. Losing is possible (player can die in battle 2 if unlucky)
4. Invalid input never crashes the game
5. All three OOP principles visible in code: inheritance (`FlatGuard : Character`), polymorphism (`virtual chooseAction()`), encapsulation (private stats)
6. Two-person team split documented in commits (each student's parts visible in git history)


