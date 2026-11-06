# The Story of Stick — v0.1 Design Pack

*Salama's deliverables: stats/balance tables + UML class diagram. Companion to the v0.1 Feature Doc.*

---

## 1. Character Stats &amp; Balance

### 1.1 Stat table


| Character     | HP  | Attack | Defense | Notes                                       |
| ------------- | --- | ------ | ------- | ------------------------------------------- |
| `PlayerStick` | 30  | 5      | 2       | Player. Heals to full HP between encounters |
| `FlatGuard`   | 20  | 4      | 1       | Enemy 1. Always attacks                     |
| `SharpLine`   | 15  | 6      | 0       | Enemy 2. Attacks; flees if HP &lt; 5        |


### 1.2 Damage formula

```
baseDamage = attacker.attackPower - defender.defense
variance   = random integer in [-1, 0, +1]      // ±10% of 5, rounded
crit       = 15% chance → damage × 2
finalDamage = max(0, (baseDamage + variance)) × (crit ? 2 : 1)
if defender is defending: finalDamage = finalDamage / 2   (rounded down)
```

### 1.3 Expected outcomes (paper playthrough)

- **Battle 1 vs FlatGuard (HP 20, def 1):** player deals \~4–5 per hit, needs \~5 hits; FlatGuard deals \~2 per hit, \~10 total damage taken. Player wins comfortably. ✔
- **Battle 2 vs SharpLine (HP 15, def 0):** player deals \~5–6 per hit, needs \~3 hits; SharpLine deals \~6 per hit, \~12–18 damage taken. Winnable but a real fight — a crit or two against the player makes losing possible. ✔
- **Combined worst case:** player takes \~28 damage before healing — with full-heal between battles, losing requires bad luck in battle 2 only. Matches acceptance criterion #3.

### 1.4 Constants (ready to drop into `Character.h`)


| Constant           | Value                       |
| ------------------ | --------------------------- |
| `CRIT_CHANCE`      | 15 (%)                      |
| `CRIT_MULTIPLIER`  | 2                           |
| `DEFEND_REDUCTION` | 2 (divide damage by this)   |
| `VARIANCE_RANGE`   | ±1                          |
| `FLEE_THRESHOLD`   | 5 (SharpLine HP below this) |
