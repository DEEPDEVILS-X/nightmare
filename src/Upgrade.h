#pragma once
#include "Balance.h"
#include <algorithm>

enum class Upgrade { Damage, Health, Speed, Reach, Spread, Roll };

// A fresh Player starts with a fresh copy of the base values.
struct RunStats {
    int hp = Balance::maxHealth;
    int maxHp = Balance::maxHealth;
    int sword = Balance::swordDamage;
    int arrow = Balance::arrowDamage;
    int arrows = 1;
    float speed = Balance::walkSpeed;
    float reach = Balance::swordRange;
    float rollDelay = Balance::rollCooldown;

    void apply(Upgrade choice) {
        using namespace Balance;
        switch (choice) {
        case Upgrade::Damage:
            sword += damageBonus;
            arrow += damageBonus;
            break;
        case Upgrade::Health:
            hp += healthBonus;
            maxHp += healthBonus;
            break;
        case Upgrade::Speed: speed += speedBonus; break;
        case Upgrade::Reach: reach += rangeBonus; break;
        case Upgrade::Spread: ++arrows; break;
        case Upgrade::Roll:
            rollDelay = std::max(minRollCooldown, rollDelay - cooldownReduction);
            break;
        }
    }
};
