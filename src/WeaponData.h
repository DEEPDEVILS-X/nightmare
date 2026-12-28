#pragma once
#include <array>

enum class WeaponId { Rapier, BoneBow, Scythe, Crossbow, HeavyBlade, ThousandEyes };

struct WeaponStats {
    const char* name;
    int damage;
    float interval;
    float reach, angle;
    int arrows;
    float speed;
    bool elite;
    bool ranged() const { return arrows>0; }
};

namespace Balance {
// W01-W06 in WeaponId order. Unused melee or ranged fields are zero.
constexpr std::array<WeaponStats,6> weapons{{
    {"SWORD",    30, .45f,  90, 100, 0,   0, false},
    {"BOW",      18, .35f,   0,   0, 1, 600, false},
    {"SCYTHE",   44, .68f, 112, 140, 0,   0, false},
    {"CROSSBOW", 14, .23f,   0,   0, 1, 740, false},
    {"HEAVY",    58, .55f, 120, 130, 0,   0, true},
    {"EYES",     23, .43f,   0,   0, 3, 660, true}
}};
constexpr int maxArrows = 5;
constexpr float arrowSpacing = 8;
constexpr const WeaponStats& baseWeapon(WeaponId id) {
    return weapons.at(static_cast<std::size_t>(id));
}
}
