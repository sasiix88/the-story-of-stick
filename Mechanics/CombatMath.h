#pragma once

// Generic combat helpers, used by the game itself (Actor) and by the
// unit tests. Templated so they work with any numeric type.

namespace combat {

// Keeps value inside [lo, hi].
template <typename T>
T clamp(T value, T lo, T hi) {
    return value < lo ? lo : (hi < value ? hi : value);
}

// Incoming damage after defense is subtracted. Damage can never drop
// below 1, so a fight can never stall at zero.
template <typename T>
T damageAfterDefense(T incoming, T defense) {
    const T raw = incoming - defense;
    return raw < T(1) ? T(1) : raw;
}

} // namespace combat
