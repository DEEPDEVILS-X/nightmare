#pragma once
#include "Balance.h"
#include "WeaponData.h"
#include <algorithm>
#include <optional>
#include <limits>

enum class Upgrade { Damage, Health, Speed, Reach, Spread, Roll, Haste, Leech, Soul, Bell, Mirror, Crit, Rend, Desperate, Corrosion, Alchemist, BloodBurst,
                     Potion, Whetstone, Frenzy, Heart, Crystal, Scythe, Crossbow, PoisonBow, BlastCrossbow, Ricochet,
                     HolySword, BellHammer, TwinBlades, Spear, SoulWheel,
                     HeavyBlade, Contract, FrozenTime, Seal, ThousandEyes, Sacrifice, Mastery };

namespace Balance {
// Keep the draw order stable for seeded V1 rooms.
struct Blessing { Upgrade id; const char* label; bool passive=false; };
constexpr std::array<Blessing,19> blessings{{
    {Upgrade::Damage,"U01 Blood Edge"}, {Upgrade::Health,"U02 Giant Heart"},
    {Upgrade::Speed,"U03 Light Bones"}, {Upgrade::Reach,"U04 Long Arms"},
    {Upgrade::Spread,"U05 Compound Eye"}, {Upgrade::Roll,"U06 Molt"},
    {Upgrade::Haste,"U07 Zeal"}, {Upgrade::Leech,"U08 Leech"},
    {Upgrade::Soul,"U09 Soul Hunt",true}, {Upgrade::Bell,"U10 Death Knell",true},
    {Upgrade::Mirror,"U11 Mirror Skin",true},
    {Upgrade::Crit,"U12 Fangs",true}, {Upgrade::Rend,"U13 Rend",true},
    {Upgrade::Desperate,"U14 Last Stand",true}, {Upgrade::Corrosion,"U15 Corrosion",true},
    {Upgrade::Alchemist,"U16 Alchemist",true}, {Upgrade::BloodBurst,"U17 Blood Burst",true},
    {Upgrade::FrozenTime,"U19 Frozen Time",true}, {Upgrade::Seal,"U20 Shell Seal",true}
}};
constexpr std::size_t blessingIndex(Upgrade id) {
    for (std::size_t i=0; i<blessings.size(); ++i)
        if (blessings[i].id==id) return i;
    return blessings.size();
}
constexpr std::array chestItems{Upgrade::Potion, Upgrade::Whetstone, Upgrade::Frenzy, Upgrade::Heart};
constexpr std::array chestGear{Upgrade::Scythe, Upgrade::Crossbow, Upgrade::PoisonBow, Upgrade::BlastCrossbow, Upgrade::Ricochet,
                               Upgrade::HolySword, Upgrade::BellHammer, Upgrade::TwinBlades, Upgrade::Spear, Upgrade::SoulWheel};
constexpr std::array houndOptions{Upgrade::HeavyBlade, Upgrade::Contract};
constexpr std::array executionerOptions{Upgrade::ThousandEyes, Upgrade::Sacrifice};
}

inline std::optional<WeaponId> weaponReward(Upgrade choice) {
    switch (choice) {
    case Upgrade::Scythe: return WeaponId::Scythe;
    case Upgrade::Crossbow: return WeaponId::Crossbow;
    case Upgrade::PoisonBow: return WeaponId::PoisonBow;
    case Upgrade::BlastCrossbow: return WeaponId::BlastCrossbow;
    case Upgrade::Ricochet: return WeaponId::Ricochet;
    case Upgrade::HolySword: return WeaponId::HolySword;
    case Upgrade::BellHammer: return WeaponId::BellHammer;
    case Upgrade::TwinBlades: return WeaponId::TwinBlades;
    case Upgrade::Spear: return WeaponId::Spear;
    case Upgrade::SoulWheel: return WeaponId::SoulWheel;
    case Upgrade::HeavyBlade: return WeaponId::HeavyBlade;
    case Upgrade::ThousandEyes: return WeaponId::ThousandEyes;
    default: return std::nullopt;
    }
}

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
    int meleeLevel=0, rangedLevel=0;
    int crystals = 0;
    float speed = Balance::walkSpeed;
    float rollDelay = Balance::rollCooldown;

    std::array<int,Balance::blessings.size()> stacks{};

    int potions = Balance::startingPotions;
    int whetstones = 0;
    int frenzyRooms = 0;
    bool contract=false, sacrifice=false;

    int layers(Upgrade id) const { return stacks.at(Balance::blessingIndex(id)); }
    float duration() const { return Balance::rollDuration + layers(Upgrade::FrozenTime)*Balance::rollExtension; }
    static int add(int value,long long extra) {
        if (extra>std::numeric_limits<int>::max()-value) throw std::overflow_error("Stat overflow");
        return value+static_cast<int>(extra);
    }
    int bellDamage() const {
        int n=layers(Upgrade::Bell);
        return n ? add(Balance::bellBaseDamage,1LL*(n-1)*Balance::bellDamageStep) : 0;
    }
    int bellRadius() const {
        int n=layers(Upgrade::Bell);
        return n ? add(Balance::bellBaseRadius,1LL*(n-1)*Balance::bellRadiusStep) : 0;
    }
    int mirrorPercent() const {
        int n=layers(Upgrade::Mirror);
        return n ? add(Balance::mirrorBase,1LL*(n-1)*Balance::mirrorStep) : 0;
    }
    int leechHundredths=0;
    int leechPercent() const { return add(0,2LL*layers(Upgrade::Leech)); }
    int critPercent() const { return add(5,12LL*layers(Upgrade::Crit)); }
    int critBonus() const { return add(50,20LL*layers(Upgrade::Rend)); }
    int lowBonus() const { return add(0,22LL*layers(Upgrade::Desperate)); }
    int corrosionDamage() const { return add(0,2LL*layers(Upgrade::Corrosion)); }
    int potionPower() const { return add(Balance::potionHeal,12LL*layers(Upgrade::Alchemist)); }
    int burstDamage() const {
        int n=layers(Upgrade::BloodBurst);
        return n ? add(18,12LL*(n-1)) : 0;
    }
    int burstRadius() const {
        int n=layers(Upgrade::BloodBurst);
        return n ? add(105,10LL*(n-1)) : 0;
    }
    int critTiers(int roll) const {
        int chance=critPercent();
        return chance/100 + (roll<chance%100);
    }
    double directPower(int damage,int roll) const {
        double low=hp<=maxHp/2 ? lowBonus() : 0;
        return damage*(100+low)*(100.0+double(critTiers(roll))*critBonus())/10000.;
    }
    void heal(int amount) {
        if (hp<=0) return;
        hp+=std::min(amount,maxHp-hp);
        if (hp==maxHp) leechHundredths=0;
    }
    void leech(int lost,int percent) {
        if (hp<=0 || hp>=maxHp || lost<=0 || percent<=0) return;
        long long credit=leechHundredths+1LL*lost*percent;
        leechHundredths=int(credit%100);
        heal(int(std::min<long long>(maxHp-hp,credit/100)));
    }

    bool drink() {
        if (hp<=0 || hp>=maxHp || potions<=0) return false;
        --potions;
        heal(potionPower());
        return true;
    }

    void onClear() {
        if (frenzyRooms>0) --frenzyRooms;
        if (contract && hp>0) heal(Balance::contractHeal);
    }

    bool equip(WeaponId id,int level=0) {
        bool ranged=Balance::baseWeapon(id).ranged();
        (ranged ? rangedId : meleeId) = id;
        (ranged ? rangedLevel : meleeLevel) = level;
        return true;
    }

    // Shared by the real attack and the card preview, including unequipped instances.
    WeaponStats effective(WeaponId id,int level) const {
        using namespace Balance;
        auto result=baseWeapon(id);
        long long bonus=1LL*whetstones*whetstoneDamage + 1LL*layers(Upgrade::Damage)*damageBonus;
        if (sacrifice) bonus+=sacrificeDamage;
        if (frenzyRooms>0) bonus+=frenzyDamage;
        double rate=1+double(attackRate)*layers(Upgrade::Haste);
        result.native=result.arrows;
        switch (id) {
        case WeaponId::Rapier: bonus+=6LL*level; result.reach+=5.f*level; break;
        case WeaponId::BoneBow: bonus+=5LL*level; result.speed+=60.f*level; break;
        case WeaponId::Scythe: bonus+=5LL*level; result.reach+=12.f*level; break;
        case WeaponId::Crossbow: bonus+=3LL*level; rate+=.08*level; break;
        case WeaponId::HeavyBlade: bonus+=12LL*level; break;
        case WeaponId::ThousandEyes: result.native=add(result.native,level); break;
        case WeaponId::PoisonBow:
            result.poison=add(poisonTick,2LL*level);
            result.duration=poisonDuration+.5*level;
            break;
        case WeaponId::BlastCrossbow: bonus+=8LL*level; result.area=splashRadius+22.f*level; break;
        case WeaponId::HolySword: result.multiplier=waveRatio+.15*level; break; // Travels to the wall.
        case WeaponId::Ricochet: result.bounces=add(bounceCount,level); break;
        case WeaponId::BellHammer:
            result.area=shockRadius+20.f*level;
            result.multiplier=shockRatio+.10*level;
            break;
        case WeaponId::TwinBlades: result.multiplier=echoRatio+.20*level; break;
        case WeaponId::Spear: result.reach+=16.f*level; result.multiplier=tipRatio+.15*level; break;
        case WeaponId::SoulWheel: result.multiplier=1+.25*level; break;
        }
        result.damage=add(result.damage,bonus);
        result.interval=float(result.interval/rate);
        if (result.ranged()) result.arrows=add(result.native,layers(Upgrade::Spread));
        else result.reach+=layers(Upgrade::Reach)*rangeBonus;
        return result;
    }
    WeaponStats melee() const { return effective(meleeId,meleeLevel); }
    WeaponStats ranged() const { return effective(rangedId,rangedLevel); }

    bool apply(Upgrade choice) {
        if (auto id=weaponReward(choice)) return equip(*id);
        auto i = Balance::blessingIndex(choice);
        using namespace Balance;
        if (i<stacks.size()) {
            if (choice==Upgrade::Alchemist) potions=add(potions,1);
            if (choice==Upgrade::Health) {
                maxHp=add(maxHp,healthBonus);
                hp+=healthBonus;
            }
            stacks[i]=add(stacks[i],1);
            speed=walkSpeed+speedBonus*layers(Upgrade::Speed);
            rollDelay=rollCooldown/(1+recoveryRate*layers(Upgrade::Roll));
            return true;
        }
        switch (choice) {
        case Upgrade::Contract:
            if (contract) return false;
            contract=true;
            break;
        case Upgrade::Sacrifice:
            if (sacrifice || maxHp<=sacrificeCost) return false;
            sacrifice=true;
            maxHp-=sacrificeCost;
            hp=std::min(hp,maxHp);
            if (hp==maxHp) leechHundredths=0;
            break;
        case Upgrade::Potion: potions=add(potions,1); break;
        case Upgrade::Whetstone: whetstones=add(whetstones,1); break;
        case Upgrade::Frenzy: frenzyRooms=add(frenzyRooms,frenzyDuration); break;
        case Upgrade::Heart:
            if (hp>=maxHp || hp<=0) return false;
            heal(heartHeal);
            break;
        case Upgrade::Crystal:
            maxHp=add(maxHp,crystalHealth);
            hp+=crystalHealth;
            ++crystals;
            break;
        default: return false;
        }
        return true;
    }
};
