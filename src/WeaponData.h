#pragma once
#include <array>
#include <stdexcept>

enum class WeaponId { Rapier, BoneBow, Scythe, Crossbow, HeavyBlade, ThousandEyes, PoisonBow, BlastCrossbow, Ricochet, HolySword, BellHammer, TwinBlades, Spear, SoulWheel };

struct WeaponStats {
    WeaponId id;
    const char* name;
    int damage;
    float interval;
    float reach, angle;
    int arrows;
    float speed;
    bool elite;
    int native=0, poison=0, bounces=0;
    float area=0;
    double duration=0, multiplier=1;
    bool ranged() const { return arrows>0; }
};

namespace Balance {
// Available weapons. Unused melee or ranged fields are zero.
constexpr std::array<WeaponStats,14> weapons{{
    {WeaponId::Rapier,       "SWORD",    30, .45f,  125, 120, 0,   0, false},
    {WeaponId::BoneBow,      "BOW",      18, .35f,   0,   0, 1, 600, false},
    {WeaponId::Scythe,       "SCYTHE",   44, .68f, 155, 160, 0,   0, false},
    {WeaponId::Crossbow,     "CROSSBOW", 14, .23f,   0,   0, 1, 740, false},
    {WeaponId::HeavyBlade,   "HEAVY",    58, .55f, 165, 150, 0,   0, true},
    {WeaponId::ThousandEyes, "EYES",     23, .43f,   0,   0, 3, 660, true},
    {WeaponId::PoisonBow,    "VENOM",   16, .46f,   0,   0, 1, 640, false},
    {WeaponId::BlastCrossbow,"BLAST",   46, .82f,   0,   0, 1, 540, false},
    {WeaponId::Ricochet,     "BOUNCE",  19, .30f,   0,   0, 1, 780, false},
    {WeaponId::HolySword, "LIGHT", 32, .58f, 140, 125, 0, 0, false},
    {WeaponId::BellHammer, "HAMMER", 62, .92f, 155, 360, 0, 0, false},
    {WeaponId::TwinBlades, "TWINS", 17, .34f, 115, 105, 0, 0, false},
    {WeaponId::Spear, "SPEAR", 39, .52f, 235, 44, 0, 0, false},
    {WeaponId::SoulWheel, "WHEEL", 25, .62f, 0, 0, 1, 570, false}
}};
constexpr float hammerOffset=100, waveHalfWidth=72;
constexpr float waveSpeed=620, shockRadius=115;
constexpr float shockDelay=.3f, echoDelay=.12f, wheelRange=300, returnTimeout=3;
constexpr double waveRatio=.65, shockRatio=.45, echoRatio=.70, tipRatio=1.5;
constexpr float tipThreshold=.70f;
constexpr int poisonTick=5, bounceCount=2;
constexpr double poisonDuration=3, poisonPeriod=.5, splashRatio=.55, bounceRatio=.85;
constexpr float splashRadius=145;
constexpr float arrowSpacing = 8;
constexpr const WeaponStats& baseWeapon(WeaponId id) {
    for (const auto& weapon : weapons)
        if (weapon.id==id) return weapon;
    throw std::out_of_range("Unknown WeaponId");
}
}
