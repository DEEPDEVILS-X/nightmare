#include "Upgrade.h"
#include <iostream>
#include <iterator>

using namespace Balance;

int main() {
    int failures = 0;
    auto check = [&](bool ok, const char* label) {
        if (!ok) {
            std::cerr << "Balance mismatch: " << label << '\n';
            ++failures;
        }
    };
    check(ordinary.hp==180 && watcher.hp==1600 && blindLord.hp==3400 && halfHealth==1700,"enemy health");
    int rooms=0, enemies=0;
    for (int d=0;d<10;++d) {
        auto m=floorStats(d+1,false), r=floorStats(d+1,true);
        check(m.hp==2*(72+8*d) && r.hp==2*(58+6*d) && m.damage==8+d && r.damage==8+d,"growth");
        check(m.chaseSpeed==112+4*d && r.shotSpeed==200+6*d,"speed");
        check(m.windup==.5f-.01f*d && m.meleeRecovery==.85f-.025f*d &&
              r.trackTime==.7f-.02f*d && r.lockTime==.45f && r.shotRecovery==1.1f-.035f*d,"timings");
        for (int count:battles[d]) {
            if (!count) continue;
            ++rooms;
            enemies+=count;
            check(count>=3 && count<=12,"encounter");
        }
    }
    check(rooms==37 && enemies==281,"ordinary totals");

    using U=Upgrade;
    constexpr std::array expected{U::Damage,U::Health,U::Speed,U::Reach,U::Spread,
                                  U::Roll,U::Haste,U::Leech,U::Soul,U::Bell,U::Mirror,U::Crit,U::Rend,U::Desperate,
                                  U::Corrosion,U::Alchemist,U::BloodBurst,U::FrozenTime,U::Seal};
    check(blessings.size()==expected.size(),"shared count");
    for (auto id : expected) check(blessingIndex(id)<blessings.size(),"shared id");
    check(chestItems==std::array{U::Potion,U::Whetstone,U::Frenzy,U::Heart} &&
          chestGear==std::array{U::Scythe,U::Crossbow,U::PoisonBow,U::BlastCrossbow,U::Ricochet,U::HolySword,U::BellHammer,U::TwinBlades,U::Spear,U::SoulWheel}, "chest");
    check(houndOptions==std::array{U::HeavyBlade,U::Contract} &&
          executionerOptions==std::array{U::ThousandEyes,U::Sacrifice}, "elites");

    auto weapon = [&](WeaponId id,int damage,float interval,float reach,float angle,
                      int arrows,float speed,bool elite) {
        const auto& w=baseWeapon(id);
        check(w.id==id && w.damage==damage && w.interval==interval && w.reach==reach &&
              w.angle==angle && w.arrows==arrows && w.speed==speed && w.elite==elite, w.name);
    };
    check(weapons.size()==14, "weapon count");
    weapon(WeaponId::Rapier,30,.45f,125,120,0,0,false);
    weapon(WeaponId::BoneBow,18,.35f,0,0,1,600,false);
    weapon(WeaponId::Scythe,44,.68f,155,160,0,0,false);
    weapon(WeaponId::Crossbow,14,.23f,0,0,1,740,false);
    weapon(WeaponId::HeavyBlade,58,.55f,165,150,0,0,true);
    weapon(WeaponId::PoisonBow,16,.46f,0,0,1,640,false);
    weapon(WeaponId::BlastCrossbow,46,.82f,0,0,1,540,false);
    weapon(WeaponId::Ricochet,19,.30f,0,0,1,780,false);
    weapon(WeaponId::HolySword,32,.58f,140,125,0,0,false);
    weapon(WeaponId::BellHammer,62,.92f,155,360,0,0,false);
    weapon(WeaponId::TwinBlades,17,.34f,115,105,0,0,false);
    weapon(WeaponId::Spear,39,.52f,235,44,0,0,false);
    weapon(WeaponId::SoulWheel,25,.62f,0,0,1,570,false);
    weapon(WeaponId::ThousandEyes,23,.43f,0,0,3,660,true);
    return failures ? 1 : 0;
}
