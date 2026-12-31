#pragma once
#include <array>
#include <stdexcept>

enum class WeaponId { Rapier, BoneBow, Scythe, Crossbow, HeavyBlade, ThousandEyes };

struct WeaponStats {
    WeaponId id;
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
// W01-W06. Unused melee or ranged fields are zero.
constexpr std::array<WeaponStats,6> weapons{{
    {WeaponId::Rapier,       "SWORD",    30, .45f,  90, 100, 0,   0, false},
    {WeaponId::BoneBow,      "BOW",      18, .35f,   0,   0, 1, 600, false},
    {WeaponId::Scythe,       "SCYTHE",   44, .68f, 112, 140, 0,   0, false},
    {WeaponId::Crossbow,     "CROSSBOW", 14, .23f,   0,   0, 1, 740, false},
    {WeaponId::HeavyBlade,   "HEAVY",    58, .55f, 120, 130, 0,   0, true},
    {WeaponId::ThousandEyes, "EYES",     23, .43f,   0,   0, 3, 660, true}
}};
constexpr float arrowSpacing = 8;
constexpr const WeaponStats& baseWeapon(WeaponId id) {
    for (const auto& weapon : weapons)
        if (weapon.id==id) return weapon;
    throw std::out_of_range("Unknown WeaponId");
}
}
