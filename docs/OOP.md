# OOP in The Story of Stick

## 1. Why OOP for this game

Other than the fact we have to use it for this class.
A turn-based game is a natural fit for object-oriented design: every participant in a battle is a *character*, every character shares common data (name, HP, attack, defense) and common behavior (taking damage, checking if alive), but each type behaves differently on its turn. Instead of one giant file of `if enemy == guard` checks, OOP lets us model each character as a **class** and let the language handle the differences. The result is code that is shorter, easier to extend (add a new enemy = add one class), and easy to divide between two developers.

## 2. The four pillars, and where they live in our code

### 2.1 Encapsulation — *data is protected inside the class*

Every character keeps its stats **private**: `hp`, `attackPower`, `defense` cannot be modified from outside the class. The only ways to change them are the class's own public methods.

```cpp
class Character {
private:
    std::string name;
    int hp;
    int attackPower;
    int defense;
    bool isDefending;
public:
    void takeDamage(int dmg);   // the ONLY way HP decreases
    bool isAlive() const;
    // getters only — no setters for hp/attack/defense
};
```

**Why it matters here:** no part of the game can "cheat" by writing `enemy.hp = 0;`. All damage flows through `takeDamage()`, which applies defense and defend-reduction rules *in one place*. If we later change the damage formula, there is exactly one function to update. This prevents bugs that are common in student games where any function can edit any variable.

### 2.2 Abstraction — *hide the details, expose the interface*

The battle engine (`Game`) never needs to know *what kind* of character it is fighting. It only knows the abstract interface: "a Character can take damage, tell me if it's alive, and choose an action."

`Character` is an **abstract class**: it cannot be instantiated directly because `chooseAction()` is a pure virtual function:

```cpp
virtual Action chooseAction() = 0;   // pure virtual = abstract
```

**Why it matters here:** the battle loop is \~20 lines long instead of 200, because it is written once against the abstraction. If we later add 5 more enemy types (v1.0), the battle loop does not change *at all* — that is the payoff of abstraction.

### 2.3 Inheritance — *shared structure comes from one base class*

`PlayerStick`, `FlatGuard`, and `SharpLine` all **inherit** from `Character`. Everything they have in common (stats, damage handling, alive check) is written once in the base class and reused:

```cpp
class PlayerStick : public Character { ... };
class FlatGuard   : public Character { ... };
class SharpLine   : public Character { ... };
```

**Why it matters here:** when the taking-damage rules changed during development, we changed one class, not three. Inheritance gives us *code reuse without copy-paste*, and models the real relationship: "a FlatGuard **is a** Character."

### 2.4 Polymorphism — *same call, different behavior*

The battle loop calls `chooseAction()` on a `Character` reference — and the correct version runs depending on the actual object type:

```cpp
// inside Game::enemyTurn()
Action a = enemy.chooseAction();   // FlatGuard? SharpLine? Game doesn't care.
```

- `FlatGuard::chooseAction()` always returns `ATTACK`
- `SharpLine::chooseAction()` returns `FLEE` when its HP &lt; 5, otherwise `ATTACK`
- `PlayerStick::chooseAction()` asks the user for input

The same one line of engine code produces three different behaviors. This is **runtime polymorphism** through `virtual` functions.

**Why it matters here:** enemy AI is completely decentralized — each enemy owns its own brain. Adding a boss in v1.0 means writing one new class, zero changes to the engine.

## 3. How the pillars work together in one turn

1. `Game` asks the player character (a `Character&`) to `chooseAction()` → **abstraction** (engine doesn't know it's a `PlayerStick`)
2. The `PlayerStick` object runs its own version → **polymorphism**
3. The chosen target takes damage via `takeDamage()`, which alone modifies HP → **encapsulation**
4. The enemies reuse that same `takeDamage()` logic they got from the base class → **inheritance**

One game turn exercises all four pillars in four lines of code.

## 4. Principles beyond the four pillars


| Principle                         | How we apply it                                                                                                               |
| --------------------------------- | ----------------------------------------------------------------------------------------------------------------------------- |
| **Single Responsibility**         | `Character` = data &amp; combat rules; `Game` = flow &amp; turns; `main.cpp` = startup only. No class tries to do everything. |
| **Don't Repeat Yourself (DRY)**   | Damage rules exist once (`takeDamage`), turn logic exists once (the battle loop), stats are printed once (`printStats`).      |
| **Interface over implementation** | The battle loop only uses the public interface of `Character`; it never reads `hp` directly.                                  |
| **Open/Closed**                   | The engine is *closed* for modification but *open* for extension: new enemies extend `Character` without touching `Game`.     |


## 5. What we learned (SDOIS reflection)

- Designing the UML **before** coding forced us to agree on method signatures first, which let both of us code in parallel and merge without conflicts.
- Making `Character` abstract caught design errors early: the compiler itself told us when something was impossible to instantiate, rather than discovering it at runtime.
- Dividing work along class boundaries (one student: player side + design; the other: engine + enemies) is what made a two-person team able to build this in the given time.