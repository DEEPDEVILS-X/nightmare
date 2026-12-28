#pragma once
#include "Balance.h"
#include <algorithm>

enum class Upgrade { Damage, Health, Speed, Reach, Spread, Roll, SwordPower, ArrowPower, Vitality };

// In enum order. Only the six shrine blessings have stack limits.
constexpr std::array<int,6> shrineLimits{3,4,3,3,2,4};

struct Experience {
    int level = 1;
    int xp = 0;
    int pending = 0;
    int required() const {
        return Balance::firstLevelXP + (level-1)*Balance::extraXPPerLevel;
    }
    void gain(int amount) {
        xp += amount;
        while (xp >= required()) {
            xp -= required();
            ++level;
            ++pending;
        }
    }
};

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

    std::array<int,shrineLimits.size()> stacks{};

    bool apply(Upgrade choice) {
        auto i = static_cast<std::size_t>(choice);
        if (i < stacks.size()) {
            if (stacks[i] >= shrineLimits[i]) return false;
            ++stacks[i];
        }
        using namespace Balance;
        switch (choice) {
        case Upgrade::SwordPower: sword += levelSword; break;
        case Upgrade::ArrowPower: arrow += levelArrow; break;
        case Upgrade::Vitality:
            hp += levelHealth;
            maxHp += levelHealth;
            break;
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
        return true;
    }
};
