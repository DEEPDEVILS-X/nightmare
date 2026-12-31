#include "Upgrade.h"
#include <iostream>
#include <iterator>

using namespace Balance;

// V1 assumptions to revisit when the corresponding gameplay changes:
// RunTests: single wave, ranged cap, room XP, fixed boss and elite HP.
// RoomTests: 3/5-shot elites and eight boss rays. WeaponTests: 90 HP and two slots.
// ExplorationTests, MinimapTests, RewardTests: first enemy or 999 damage clears.
// RewardTests checks the shared V2 pool.
int main() {
    int failures = 0;
    auto check = [&](bool ok, const char* label) {
        if (!ok) {
            std::cerr << "V1 mismatch: " << label << '\n';
            ++failures;
        }
    };
    check(ordinary.hp==90 && ordinary.damage==10 && ordinary.chaseSpeed==115 &&
          ordinary.windup==.5f && ordinary.meleeRecovery==.85f, "chaser");
    check(ordinary.trackTime==.7f && ordinary.lockTime==.45f &&
          ordinary.shotRecovery==1.1f && ordinary.shotSpeed==200, "shooter");
    int rooms=0, enemies=0;
    for (const auto& floor : battles) {
        for (auto group : floor) {
            int count=group.chasers+group.shooters;
            if (!count) continue;
            ++rooms;
            enemies+=count;
            check(count<=4 && group.chasers>=1 && group.shooters<=2, "encounter");
        }
    }
    check(rooms==37 && enemies==107, "ordinary totals");

    using U=Upgrade;
    constexpr std::array expected{U::Damage,U::Health,U::Speed,U::Reach,U::Spread,
                                  U::Roll,U::Haste,U::Leech,U::Soul,U::Bell,U::Mirror,U::Crit,U::Rend,U::Desperate,
                                  U::Corrosion,U::Alchemist,U::BloodBurst,U::FrozenTime,U::Seal};
    check(blessings.size()==expected.size(),"shared count");
    for (auto id : expected) check(blessingIndex(id)<blessings.size(),"shared id");
    check(chestItems==std::array{U::Potion,U::Whetstone,U::Frenzy,U::Heart} &&
          chestGear==std::array{U::Scythe,U::Crossbow}, "chest");
    check(houndOptions==std::array{U::HeavyBlade,U::Contract} &&
          executionerOptions==std::array{U::ThousandEyes,U::Sacrifice}, "elites");

    auto weapon = [&](WeaponId id,int damage,float interval,float reach,float angle,
                      int arrows,float speed,bool elite) {
        const auto& w=baseWeapon(id);
        check(w.id==id && w.damage==damage && w.interval==interval && w.reach==reach &&
              w.angle==angle && w.arrows==arrows && w.speed==speed && w.elite==elite, w.name);
    };
    check(weapons.size()==6, "weapon count");
    weapon(WeaponId::Rapier,30,.45f,90,100,0,0,false);
    weapon(WeaponId::BoneBow,18,.35f,0,0,1,600,false);
    weapon(WeaponId::Scythe,44,.68f,112,140,0,0,false);
    weapon(WeaponId::Crossbow,14,.23f,0,0,1,740,false);
    weapon(WeaponId::HeavyBlade,58,.55f,120,130,0,0,true);
    weapon(WeaponId::ThousandEyes,23,.43f,0,0,3,660,true);
    return failures ? 1 : 0;
}
