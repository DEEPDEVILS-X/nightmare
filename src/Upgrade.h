#pragma once
#include "Balance.h"
#include <algorithm>

enum class Upgrade { Damage, Health, Speed, Reach, Spread, Roll, SwordPower, ArrowPower, Vitality,
                     Potion, Whetstone, Frenzy, Heart, Crystal };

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

    int potions = Balance::startingPotions;
    int whetstones = 0;
    int frenzyRooms = 0;

    bool drink() {
        if (hp<=0 || hp>=maxHp || potions<=0) return false;
        --potions;
        hp = std::min(maxHp,hp+Balance::potionHeal);
        return true;
    }

    void onClear() {
        if (frenzyRooms>0 && --frenzyRooms==0) {
            sword -= Balance::frenzyDamage;
            arrow -= Balance::frenzyDamage;
        }
    }

    bool apply(Upgrade choice) {
        auto i = static_cast<std::size_t>(choice);
        if (i < stacks.size()) {
            if (stacks[i] >= shrineLimits[i]) return false;
            ++stacks[i];
        }
        using namespace Balance;
        switch (choice) {
        case Upgrade::Potion:
            if (potions>=potionLimit) return false;
            ++potions;
            break;
        case Upgrade::Whetstone:
            if (whetstones>=whetstoneLimit) return false;
            ++whetstones;
            sword += whetstoneDamage;
            arrow += whetstoneDamage;
            break;
        case Upgrade::Frenzy:
            if (frenzyRooms>0) return false;
            frenzyRooms = frenzyDuration;
            sword += frenzyDamage;
            arrow += frenzyDamage;
            break;
        case Upgrade::Heart:
            if (hp>=maxHp) return false;
            hp = std::min(maxHp,hp+heartHeal);
            break;
        case Upgrade::Crystal:
            hp += crystalHealth;
            maxHp += crystalHealth;
            break;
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
