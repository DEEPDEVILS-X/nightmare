#pragma once
#include "Balance.h"
#include "WeaponData.h"
#include <algorithm>

enum class Upgrade { Damage, Health, Speed, Reach, Spread, Roll, SwordPower, ArrowPower, Vitality,
                     Potion, Whetstone, Frenzy, Heart, Crystal, Scythe, Crossbow,
                     HeavyBlade, Contract, FrozenTime, Seal, ThousandEyes, Sacrifice };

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
    WeaponId meleeId = WeaponId::Rapier;
    WeaponId rangedId = WeaponId::BoneBow;
    int meleeBonus = 0, rangedBonus = 0;
    float speed = Balance::walkSpeed;
    float rollDelay = Balance::rollCooldown;

    std::array<int,shrineLimits.size()> stacks{};

    int potions = Balance::startingPotions;
    int whetstones = 0;
    int frenzyRooms = 0;
    bool contract=false, frozenTime=false, seal=false, sacrifice=false;

    bool drink() {
        if (hp<=0 || hp>=maxHp || potions<=0) return false;
        --potions;
        hp = std::min(maxHp,hp+Balance::potionHeal);
        return true;
    }

    void onClear() {
        if (frenzyRooms>0) --frenzyRooms;
        if (contract && hp>0) hp=std::min(maxHp,hp+Balance::contractHeal);
    }

    bool equip(WeaponId id) {
        const auto& next = Balance::baseWeapon(id);
        auto& slot = next.ranged() ? rangedId : meleeId;
        if (slot==id || (Balance::baseWeapon(slot).elite && !next.elite)) return false;
        slot = id;
        return true;
    }

    WeaponStats effective(WeaponId id) const {
        using namespace Balance;
        auto result = baseWeapon(id);
        int permanent = whetstones*whetstoneDamage + stacks[int(Upgrade::Damage)]*damageBonus;
        permanent += result.ranged() ? rangedBonus : meleeBonus;
        if (sacrifice) permanent+=sacrificeDamage;
        result.damage += permanent + (frenzyRooms>0 ? frenzyDamage : 0);
        if (result.ranged())
            result.arrows = std::min(maxArrows,result.arrows + stacks[int(Upgrade::Spread)]);
        else
            result.reach += stacks[int(Upgrade::Reach)]*rangeBonus;
        return result;
    }
    WeaponStats melee() const { return effective(meleeId); }
    WeaponStats ranged() const { return effective(rangedId); }

    bool apply(Upgrade choice) {
        auto i = static_cast<std::size_t>(choice);
        if (i < stacks.size()) {
            if (stacks[i] >= shrineLimits[i]) return false;
            ++stacks[i];
        }
        using namespace Balance;
        switch (choice) {
        case Upgrade::HeavyBlade: return equip(WeaponId::HeavyBlade);
        case Upgrade::ThousandEyes: return equip(WeaponId::ThousandEyes);
        case Upgrade::Contract:
            if (contract) return false;
            contract=true;
            break;
        case Upgrade::FrozenTime:
            if (frozenTime) return false;
            frozenTime=true;
            break;
        case Upgrade::Seal:
            if (seal) return false;
            seal=true;
            break;
        case Upgrade::Sacrifice:
            if (sacrifice || maxHp<=sacrificeCost) return false;
            sacrifice=true;
            maxHp-=sacrificeCost;
            hp=std::min(hp,maxHp);
            break;
        case Upgrade::Scythe: return equip(WeaponId::Scythe);
        case Upgrade::Crossbow: return equip(WeaponId::Crossbow);
        case Upgrade::Potion:
            if (potions>=potionLimit) return false;
            ++potions;
            break;
        case Upgrade::Whetstone:
            if (whetstones>=whetstoneLimit) return false;
            ++whetstones;
            break;
        case Upgrade::Frenzy:
            if (frenzyRooms>0) return false;
            frenzyRooms = frenzyDuration;
            break;
        case Upgrade::Heart:
            if (hp>=maxHp) return false;
            hp = std::min(maxHp,hp+heartHeal);
            break;
        case Upgrade::Crystal:
            hp += crystalHealth;
            maxHp += crystalHealth;
            break;
        case Upgrade::SwordPower: meleeBonus += levelSword; break;
        case Upgrade::ArrowPower: rangedBonus += levelArrow; break;
        case Upgrade::Vitality:
            hp += levelHealth;
            maxHp += levelHealth;
            break;

        case Upgrade::Health:
            hp += healthBonus;
            maxHp += healthBonus;
            break;
        case Upgrade::Speed: speed += speedBonus; break;
        case Upgrade::Damage:
        case Upgrade::Reach:
        case Upgrade::Spread: break; // effective() reads their stack counts.
        case Upgrade::Roll:
            rollDelay = std::max(minRollCooldown, rollDelay - cooldownReduction);
            break;
        }
        return true;
    }
};
