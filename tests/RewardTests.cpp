#include "Room.h"
#include "Minimap.h"
#include <cmath>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
int checks=0;
void check(bool ok,const char* name) {
    if (!ok) throw std::runtime_error(name);
    assert(ok);
    ++checks;
}

void tick(Room& g,bool use=false) {
    g.update(0,{},Balance::playerSpawn,false,false,false,true,use);
}

void pressAt(Room& g,Vector2 p) {
    g.player.enterRoom(p,false);
    tick(g);
    tick(g,true);
}

#ifndef NDEBUG
void clearGuards(Room& g) {
    for (auto& e:g.combat.enemies) e->takeDamage(999);
    tick(g);
    for (int i=0;i<18;++i) g.update(.05f,{},{},false,false,false);
    check(g.locked() && g.combat.enemies.size()==1,"leader arrival");
}
#endif

void approach(Room& g) {
    g.start();
    for (int i=1;i<=2;++i) {
        pressAt(g,{1102,420});
        check(g.locked() && g.currentRoom().id==i,"first floor battle");
        for (auto& e : g.combat.enemies) e->takeDamage(999);
        tick(g);
        if (g.screen==Screen::LevelUp) g.pauseOrResume();
        check(g.screen==Screen::Battle && !g.locked(),"no clear reward");
    }
    pressAt(g,{560,18});
    check(g.currentRoom().kind==Dungeon::Kind::Shrine && g.experience.xp==30,"shrine arrival");
}

void drink(Room& g,bool roll=false) {
    g.update(.01f,{},Balance::playerSpawn,roll,false,false,true,false,true);
}

void potions() {
    Room g(44);
    g.start();
    const auto& s=g.player.attributes();
    drink(g);
    check(s.potions==1 && s.hp==100,"full health");
    g.player.takeHit(20);
    g.pauseOrResume();
    drink(g);
    check(s.potions==1 && s.hp==80,"paused potion");
    g.pauseOrResume();
    drink(g,true);
    drink(g);
    check(s.potions==1 && s.hp==80,"roll potion");
    for (int i=0;i<20;++i) g.update(.05f,{},{},false,false,false);
    drink(g);
    drink(g);
    check(s.potions==0 && s.hp==100,"80 to 100 once");
    g.player.takeHit(70);
    drink(g);
    check(s.hp==30 && !s.potions,"empty inventory");
    for (int i=0;i<4;++i) g.player.upgrade(Upgrade::Potion);
    check(s.potions==4,"inventory grows");
    pressAt(g,{1102,420});
    drink(g);
    check(g.locked() && s.hp==65 && s.potions==3,"combat heal 35");
    g.player.upgrade(Upgrade::Heart);
    check(s.hp==90,"instant heal 25");
    check(g.player.upgrade(Upgrade::Heart) && s.hp==100 &&
          !g.player.upgrade(Upgrade::Heart),"instant clamp and full rejection");
}

void reachChest(Room& g) {
    g.start();
    pressAt(g,{1102,420});
    for (auto& e:g.combat.enemies) e->takeDamage(999);
    tick(g);
    pressAt(g,{560,18});
    check(g.currentRoom().kind==Dungeon::Kind::Chest,"chest room");
}

void cachedWeapon() {
    Room g(15);
    reachChest(g);
    pressAt(g,Balance::playerSpawn);
    auto saved=g.offers();
    g.pauseOrResume();
    g.player.upgrade(saved.at(1));
    g.player.cycleWeapon();
    pressAt(g,Balance::playerSpawn);
    check(g.offers()==std::vector<Upgrade>{saved[0],saved[2]},"remove cached duplicate without reroll");
    g.choose(0);
    check(g.currentRoom().claimed,"other reward remains available");
#ifndef NDEBUG
    for (int floor : {4,8}) {
        g.testElite(floor);
        clearGuards(g);
        g.player.upgrade(floor==4 ? Upgrade::HeavyBlade : Upgrade::ThousandEyes);
        g.player.cycleWeapon();
        auto& elite=*g.combat.enemies.at(0);
        elite.takeDamage(elite.hp);
        tick(g);
        g.pauseOrResume();
        pressAt(g,Balance::playerSpawn);
        check(g.offers()==std::vector<Upgrade>{floor==4 ? Upgrade::Contract : Upgrade::Sacrifice},
              "elite chest excludes stored weapon");
    }
#endif
}

void chests() {
    Room g(90);
    reachChest(g);
    pressAt(g,{613,420});
    check(g.screen==Screen::Battle,"chest range");
    pressAt(g,{612,420});
    auto choices=g.offers();
    check(g.screen==Screen::Chest && choices==std::vector<Upgrade>{Upgrade::Potion,Upgrade::HolySword,Upgrade::PoisonBow},"first chest");
    g.choose(3);
    check(!g.currentRoom().claimed && g.screen==Screen::Chest,"no fourth item");
    g.pauseOrResume();
    tick(g,true);
    check(g.screen==Screen::Battle,"held E cannot reopen");
    pressAt(g,{560,822});
    pressAt(g,{560,18});
    pressAt(g,Balance::playerSpawn);
    check(g.offers()==choices,"saved chest");
    g.choose(0);
    g.choose(0);
    pressAt(g,{560,822});
    pressAt(g,{560,18});
    pressAt(g,Balance::playerSpawn);
    check(g.screen==Screen::Battle && g.player.attributes().potions==2 &&
          Minimap::build(g).cells.at(4).claimed && !g.currentFloor().rooms[5].claimed,"one claim only");

    reachChest(g);
    for (auto id : {Upgrade::HolySword,Upgrade::BellHammer,Upgrade::TwinBlades,Upgrade::Spear,Upgrade::SoulWheel})
        g.player.upgrade(id);
    g.player.upgrade(Upgrade::Scythe);
    g.player.upgrade(Upgrade::PoisonBow);
    g.player.upgrade(Upgrade::BlastCrossbow);
    g.player.upgrade(Upgrade::Ricochet);
    g.player.upgrade(Upgrade::Crossbow);
    for (int i=0;i<3;++i) g.player.upgrade(Upgrade::Whetstone);
    check(g.player.upgrade(Upgrade::Whetstone) && g.player.attributes().melee().damage==60 &&
          g.player.attributes().ranged().damage==30,"four stones");
    g.player.upgrade(Upgrade::Frenzy);
    pressAt(g,Balance::playerSpawn);
    check(g.offers().size()==3 && g.offers()[0]==Upgrade::Potion && !weaponReward(g.offers()[1]) &&
          !weaponReward(g.offers()[2]) && g.offers()[1]!=g.offers()[2] &&
          g.offers()[1]!=Upgrade::Potion && g.offers()[2]!=Upgrade::Potion,"three different items after collecting all ordinary weapons");
    auto saved=g.offers();
    g.choose(3);
    check(!g.currentRoom().claimed,"invalid fourth option");
    g.pauseOrResume();
    g.player.upgrade(Upgrade::Potion);
    g.player.upgrade(Upgrade::Potion);
    pressAt(g,Balance::playerSpawn);
    check(g.screen==Screen::Chest && g.offers()==saved && !g.currentRoom().claimed,
          "potion still available without reroll");
    g.choose(1);
    g.choose(1);
    check(g.currentRoom().claimed && g.player.collection(false).size()==6 &&
          g.player.collection(true).size()==6,"item-only chest keeps collection unchanged");
    check(g.player.upgrade(Upgrade::Crystal) && g.player.health()==105 &&
          g.player.attributes().maxHp==105,"single crystal");
    reachChest(g);
    const auto& s=g.player.attributes();
    check(s.potions==1 && !s.frenzyRooms && !s.whetstones && s.melee().damage==30 && s.ranged().damage==18 &&
          s.maxHp==100 && !g.currentRoom().claimed,"fresh inventory");
    for (int i=0;i<16;++i) g.update(.05f,{},{},false,false,false);
    g.player.takeHit(10);
    g.player.upgrade(Upgrade::Scythe);
    g.player.upgrade(Upgrade::Crossbow);
    for (int i=0;i<3;++i) g.player.upgrade(Upgrade::Whetstone);
    g.player.upgrade(Upgrade::Frenzy);
    pressAt(g,Balance::playerSpawn);
    check(g.offers().size()==3 && g.offers()[0]==Upgrade::Potion,"first floor priority");
    drink(g);
    check(s.hp==90 && s.potions==1,"chest panel blocks potion");
    g.pauseOrResume();
    drink(g);
    pressAt(g,Balance::playerSpawn);
    g.choose(0);
    check(g.currentRoom().claimed && s.potions==1,"other choice still valid");

    // A full-health heart cannot be selected.
    check(!g.player.upgrade(Upgrade::Heart),"heart unavailable at full health");
}

void frenzy() {
    Room g(24);
    reachChest(g);
    for (int i=0;i<2;++i) g.player.upgrade(Upgrade::Potion);
    for (int i=0;i<3;++i) g.player.upgrade(Upgrade::Whetstone);
    g.player.upgrade(Upgrade::Frenzy);
    const auto& s=g.player.attributes();
    pressAt(g,{560,822});
    pressAt(g,{1102,420});
    g.player.upgrade(Upgrade::Mirror);
    for (int i=0;i<160;++i) g.combat.triggerPassives(.05f,g.player);
    check(s.frenzyRooms==2 && s.melee().damage==52 && s.ranged().damage==40,
          "no cost on revisit");
    g.combat.enemies.front()->takeDamage(999);
    tick(g);
    check(s.frenzyRooms==2,"partial combat");
    g.pauseOrResume();
    for (auto& e:g.combat.enemies) e->takeDamage(999);
    tick(g);
    check(s.frenzyRooms==1,"first clear");
    g.experience.gain(10);
    g.openLevelUp();
    auto deferred=g.offers();
    check(deferred.size()==3,"defer before stairs");
    g.pauseOrResume();
    pressAt(g,{560,18});
    pressAt(g,{560,822});
    pressAt(g,{560,822});
    pressAt(g,Balance::playerSpawn);
    tick(g);
    tick(g,true);
    for (int i=0;i<20 && g.screen==Screen::Descending;++i) g.update(.05f,{},{},false,false,false);
    g.openLevelUp();
    check(g.screen==Screen::LevelUp && g.offers()==deferred,"deferred cards survive floor change");
    g.pauseOrResume();
    check(g.player.charges()==1 && std::abs(g.player.secondsLeft(Upgrade::Mirror)-2)<.00001,
          "stairs preserve charges and progress");
    check(g.floorNumber==2 && s.frenzyRooms==1 && s.potions==3,"carry to next floor");
    pressAt(g,{560,18});
    g.player.upgrade(Upgrade::Damage);
    g.player.switchWeapon();
    g.player.attack(g.combat);
    check(g.combat.arrows.at(0).damage==44 && s.melee().damage==56,"second combat with blessing");
    for (auto& e : g.combat.enemies) e->takeDamage(999);
    tick(g);
    g.openLevelUp();
    check(g.offers()==deferred,"preserve deferred cards after more kills");
    g.pauseOrResume();
    check(!s.frenzyRooms && s.melee().damage==46 && s.ranged().damage==34 && s.whetstones==3,"expire only temporary bonus");
}

void growth() {
    using U=Upgrade;
    RunStats s;
    for (int i=0;i<4;++i) s.apply(U::Haste);
    check(std::abs(s.melee().interval-.28125f)<.00001f,"haste");
    for (int i=0;i<6;++i) s.apply(U::Roll);
    check(std::abs(s.rollDelay-1.2f/2.2f)<.00001f,"roll below .6");
    s.apply(U::Frenzy);
    s.apply(U::Frenzy);
    check(s.frenzyRooms==4 && s.melee().damage==40,"extend duration only");
    for (auto card: Balance::blessings)
        for (int i=0;i<31;++i) check(s.apply(card.id),"repeatable shared upgrades");
    check(s.maxHp==658 && s.hp==658 && s.speed==716 && s.melee().reach==559 &&
          s.ranged().arrows==32 && s.melee().damage==164,"unlimited stats");
    Player player;
    player.upgrade(U::Seal);
    player.upgrade(U::Seal);
    player.enterRoom(Balance::playerSpawn,true);
    for (int i=0;i<3;++i) {
        for (int j=0;j<16;++j) player.update(.05f,{},{},false);
        player.takeHit();
        check(player.health()==(i==2 ? 90 : 100),"two shields per encounter");
    }
    player.enterRoom(Balance::playerSpawn,false);
    check(!player.shieldReady(),"safe room does not refresh");
    Player roller;
    for (int i=0;i<30;++i) roller.upgrade(U::Roll);
    roller.upgrade(U::FrozenTime);
    roller.upgrade(U::FrozenTime);
    for (int i=0;i<6;++i) roller.update(.05f,{1,0},{},true);
    check(!roller.rolling() && roller.isInvincible() && std::abs(roller.position().x-704)<.001f,
          "long roll cannot restart early, keeps distance and grants guard");
}

void shrine() {
    Room g(88);
    approach(g);
    pressAt(g,{613,420});
    check(g.screen==Screen::Battle,"53 outside");
    pressAt(g,{612,420});
    check(g.screen==Screen::Reward,"52 inside");
    auto choices=g.offers();
    check(choices.size()==3 && choices[0]!=choices[1] && choices[0]!=choices[2] &&
          choices[1]!=choices[2],"different options");
    g.update(.05f,{1,0},{},true,true,true);
    check(g.player.position().x==612 && !g.player.rolling() && !g.player.usingBow(),"frozen shrine");
    g.choose(-1);
    g.choose(3);
    check(g.screen==Screen::Reward && !g.currentRoom().claimed,"invalid selection");
    g.pauseOrResume();
    pressAt(g,{560,822});
    pressAt(g,{560,18});
    pressAt(g,Balance::playerSpawn);
    check(g.offers()==choices,"no reroll on revisit");
    RunStats preview=g.player.attributes();
    preview.apply(choices[0]);
    g.choose(0);
    const auto& s=g.player.attributes();
    check(s.stacks==preview.stacks && s.hp==preview.hp && s.maxHp==preview.maxHp &&
          s.melee().damage==preview.melee().damage && s.ranged().damage==preview.ranged().damage && s.speed==preview.speed &&
          s.melee().reach==preview.melee().reach && s.ranged().arrows==preview.ranged().arrows && s.rollDelay==preview.rollDelay,"preview matches");
    check(g.screen==Screen::Battle && g.currentRoom().claimed &&
          Minimap::build(g).cells.at(5).claimed,"claimed state");
    pressAt(g,{560,822});
    pressAt(g,{560,18});
    pressAt(g,Balance::playerSpawn);
    g.choose(0);
    check(g.screen==Screen::Battle && s.stacks==preview.stacks && g.experience.xp==30,"no repeat");
    Room other(88);
    approach(other);
    pressAt(other,Balance::playerSpawn);
    check(other.offers()==choices,"repeatable seed");
    for (int i=0;i<4;++i) other.player.upgrade(choices[0]);
    other.choose(0);
    check(other.currentRoom().claimed && other.player.attributes().layers(choices[0])==5,"no cap");
}

void sharedDraws() {
    for (unsigned seed=0;seed<40;++seed) {
        Room a(seed), b(seed);
        a.start(); b.start();
        a.experience.gain(100); b.experience.gain(100);
        for (Room* g : {&a,&b}) g->openLevelUp();
        auto cards=a.offers();
        check(cards.size()==3 && cards[0]!=cards[1] && cards[0]!=cards[2] && cards[1]!=cards[2],
              "unique cards");
        check(Balance::blessingIndex(cards[0])<8 && Balance::blessingIndex(cards[1])>=8 &&
              Balance::blessingIndex(cards[1])<19 && (cards[2]==Upgrade::Mastery || Balance::blessingIndex(cards[2])<19),"implemented pool");
        a.pauseOrResume();
        pressAt(a,{1102,420});
        a.openLevelUp();
        check(a.offers()==cards && b.offers()==cards,"level cache across rooms and seeds");
        a.choose(0); b.choose(0);
        check(a.offers()==b.offers() && a.experience.pending==1,"next independent draw");
    }
}

void masteryDraws() {
    using U=Upgrade;
    Room g(2026);
    g.start();
    g.player.upgrade(U::Ricochet);
    g.player.upgrade(U::Ricochet);
    const auto selected=g.player.current(true).number;
    std::set<U> seen;
    int misses=0,total=0,forced=0;
    for (int i=1;i<=100;++i) {
        g.experience.gain(g.experience.required());
        g.openLevelUp();
        auto cards=g.offers();
        seen.insert(cards.begin(),cards.end());
        auto target=g.masteryTarget();
        check((cards[2]==U::Mastery)==(target!=0),"only mastery carries target");
        if (misses==2) { check(target!=0,"third ordinary draw guaranteed"); ++forced; }
        if (target) {
            ++total;
            misses=0;
            check((target==selected)==(total%3!=0) && g.player.instance(target),"third mastery targets another instance");
        } else ++misses;
        if (total==1 && target) {
            g.pauseOrResume();
            g.player.cycleWeapon();
            g.player.cycleWeapon();
            g.openLevelUp();
            check(g.masteryTarget()==selected && g.offers()==cards,"C and L preserve target");
            g.choose(2);
            check(g.player.current(true).level==0 && g.player.attributes().ranged().bounces==2,
                  "same name unbound gun untouched");
            g.player.cycleWeapon();
            check(g.player.current(true).level==1 && g.player.attributes().ranged().bounces==3,
                  "bound gun only");
        } else g.choose(0);
    }
    check(seen.size()==20 && seen.count(U::Mastery),"all twenty reachable");
    std::cout<<"seed=2026 draws=100 ids="<<seen.size()<<" mastery="<<total<<" guaranteed="<<forced<<'\n';
    bool cached=false;
    for (int seed=0;seed<60 && !cached;++seed) {
        Room r(seed);
        approach(r);
        pressAt(r,Balance::playerSpawn);
        auto target=r.masteryTarget();
        if (!target) continue;
        auto cards=r.offers();
        r.pauseOrResume();
        r.player.switchWeapon();
        pressAt(r,Balance::playerSpawn);
        check(r.offers()==cards && r.masteryTarget()==target,"shrine target frozen");
        r.choose(2);
        check(r.player.instance(target)->level==1,"shrine mastery");
        cached=true;
    }
    check(cached,"ordinary shrine mastery reachable");
#ifndef NDEBUG
    bool doubled=false;
    for (int seed=0;seed<80 && !doubled;++seed) {
        Room r(seed);
        r.testElite(6);
        clearGuards(r);
        auto& elite=*r.combat.enemies.at(0);
        elite.takeDamage(elite.hp);
        tick(r);
        r.pauseOrResume();
        r.player.switchWeapon();
        pressAt(r,Balance::playerSpawn);
        check(r.offers().size()==3 && r.offers()[0]==U::FrozenTime && r.offers()[1]==U::Seal,"elite guaranteed pair");
        if (!r.masteryTarget()) continue;
        check(r.masteryTarget()==r.player.current(true).number,"bind at first opening");
        r.choose(2);
        check(r.player.current(true).level==2 && r.player.attributes().ranged().damage==28,"double mastery");
        doubled=true;
    }
    check(doubled,"elite mastery reachable");
#endif
}

void passiveClocks() {
    using U=Upgrade;
    for (int fps : {30,60,144}) {
        Player p;
        Combat c;
        for (auto id : {U::Soul,U::Bell,U::Mirror}) p.upgrade(id);
        c.enemies.push_back(std::make_unique<Boss>(p.position(),Vector2{735,420}));
        for (int i=0;i<60*fps;++i) c.triggerPassives(1.f/fps,p);
        check(p.charges()==12 && c.arrows.size()==12 && c.enemies[0]->hp==1600-12*38,
              "12 cycles per minute, inclusive bell radius");
    }
    Player archer;
    archer.upgrade(U::Soul);
    Combat flight;
    flight.enemies.push_back(std::make_unique<Chaser>(Vector2{1050,420}));
    for (int i=0;i<99;++i) flight.triggerPassives(.05f,archer);
    flight.update(.05f,archer,true);
    check(std::abs(flight.arrows.at(0).lifetime-3)<.00001 &&
          std::abs(flight.arrows.at(0).tip.x-archer.position().x)<.001,"no pre-launch movement");
    flight.update(.05f,archer,true);
    check(std::abs(flight.arrows.at(0).tip.x-archer.position().x-26)<.001,"520 units per second");
    Room g(42);
    g.start();
    auto& p=g.player;
    auto advance=[&](int n) {
        while (n--) g.update(.05f,{},{},false,false,false);
    };
    p.upgrade(U::Mirror);
    advance(110);
    check(!p.charges() && p.secondsLeft(U::Mirror)==5,"no idle charging");
    pressAt(g,{1102,420});
    advance(60);
    g.pauseOrResume();
    advance(110);
    g.pauseOrResume();
    g.experience.gain(40);
    g.openLevelUp();
    advance(110);
    g.pauseOrResume();
    check(std::abs(p.secondsLeft(U::Mirror)-2)<.00001,"pause and reward freeze");
    p.upgrade(U::Mirror);
    p.upgrade(U::Soul);
    for (auto& e:g.combat.enemies) e->takeDamage(999);
    advance(1);
    pressAt(g,{1102,420});
    advance(39);
    g.update(.04f,{},{},false,false,false);
    check(!p.charges() && std::abs(p.secondsLeft(U::Mirror)-.01)<.00001,"4.99 seconds");
    g.update(.01f,{},{},true,false,false);
    check(p.rolling() && p.charges()==1 && std::abs(p.secondsLeft(U::Soul)-3)<.00001,
          "3+2 across rooms while rolling, independent acquisition");
    for (auto& e:g.combat.enemies) e->takeDamage(999);
    tick(g);
    advance(110);
    check(p.charges()==1 && std::abs(p.secondsLeft(U::Soul)-3)<.00001,"clear freezes clocks");
    g.start();
    check(!p.charges() && p.secondsLeft(U::Soul)==5,"restart resets clocks");
}

void hunting() {
    using U=Upgrade;
    Player p;
    Combat c;
    for (int i=0;i<3;++i) p.upgrade(U::Soul);
    p.upgrade(U::Bell);
    p.upgrade(U::Mirror);
    p.upgrade(U::Leech);
    p.upgrade(U::Corrosion);
    p.takeHit(40);
    auto add=[&](float x) {
        c.enemies.push_back(std::make_unique<Chaser>(Vector2{x,420}));
        return c.enemies.back()->id;
    };
    add(600);
    c.enemies[0]->takeDamage(c.enemies[0]->hp-30);
    auto first=add(860), second=add(260);
    std::swap(c.enemies[1],c.enemies[2]);
    for (int i=0;i<100;++i) c.triggerPassives(.05f,p);
    check(!c.enemies[0]->hp && p.charges()==1 && c.arrows.size()==3 &&
          c.arrows[0].target==first && c.arrows[1].target==second && c.arrows[2].target==first,
          "bell before hunt, stable ties, cyclic targeting");
    c.arrows.resize(1);
    c.living(first)->takeDamage(999);
    c.update(.05f,p);
    auto& arrow=c.arrows.at(0);
    check(arrow.target==second && std::abs(arrow.direction.x-std::cos(27*.01745329252))<.001,
          "retarget with turn limit");
    arrow.tip={400,420};
    arrow.direction={-1,0};
    auto blocker=add(367);
    c.update(.05f,p);
    check(c.arrows.empty() && c.living(blocker)->hp==180-24 && !c.living(blocker)->corrosion.damage &&
          p.health()==60 && !p.attributes().leechHundredths,"first hit, no on-hit effects");
    c.arrows.push_back({p.position(),{1,0},24,520,playerId,{},second,.01});
    c.update(.05f,p);
    check(c.arrows.empty(),"expire at lifetime");
    for (auto& e:c.enemies) e->takeDamage(999);
    for (int i=0;i<100;++i) c.triggerPassives(.05f,p);
    check(c.arrows.empty() && p.charges()==1,"no target no charging");
    add(600);
    c.enemies.back()->takeDamage(c.enemies.back()->hp-30);
    for (int i=0;i<100;++i) c.triggerPassives(.05f,p);
    check(c.arrows.empty() && p.charges()==2 && !c.enemies.back()->hp,"10 seconds, no orphan volley");
}

void mirrors() {
    using U=Upgrade;
    Player p;
    Combat c;
    p.upgrade(U::Seal);
    p.upgrade(U::Mirror);
    p.enterRoom(Balance::playerSpawn,true);
    c.enemies.push_back(std::make_unique<Chaser>(Vector2{500,420}));
    auto& source=*c.enemies.front();
    for (int i=0;i<200;++i) c.triggerPassives(.05f,p);
    auto wait=[&] { for (int i=0;i<16;++i) p.update(.05f,{},{},false); };
    p.takeHit(10,source.id,&source);
    check(p.charges()==2 && p.shieldReady(),"entry invincibility");
    wait();
    p.update(.01f,{1,0},{},true);
    p.takeHit(10,source.id,&source);
    check(p.charges()==2 && p.shieldReady(),"roll saves mirror");
    wait();
    source.center={p.position().x-50,420};
    source.update(0,p,c.shots);
    source.update(Balance::windup,p,c.shots);
    p.takeHit(10,source.id,&source);
    check(source.hp==180-15 && p.charges()==1 && p.shieldReady() && p.health()==100,
          "melee reflection before shield, same frame protection");
    wait();
    c.shots.push_back({p.position(),{},10,0,source.id});
    c.enemies.clear();
    c.enemies.push_back(std::make_unique<Chaser>(Vector2{100,100}));
    c.update(0,p);
    check(!p.charges() && p.shieldReady() && p.health()==100 && c.enemies[0]->hp==180,
          "dead attacker blocked without redirection");
    wait();
    p.takeHit(10,c.enemies[0]->id);
    check(!p.shieldReady() && p.health()==100,"shield after mirror exhausted");
    wait();
    p.upgrade(U::Mirror);
    for (int i=0;i<100;++i) c.triggerPassives(.05f,p);
    auto pos=p.position();
    Boss boss(pos,pos);
    boss.state=Boss::State::Dash;
    boss.update(0,p,c.shots);
    check(boss.hp==boss.maxHp-36 && !p.charges() && p.health()==100,"225 percent dash reflection");
}

void combatPassives() {
    using U=Upgrade;
    RunStats stats;
    check(stats.critTiers(4)==1 && stats.critTiers(5)==0,"base five percent");
    for (int i=0;i<10;++i) stats.apply(U::Crit);
    int doubles=0;
    for (int roll=0;roll<100;++roll) {
        check(stats.critTiers(roll)==(roll<25 ? 2 : 1),"125 percent tier boundary");
        doubles+=stats.critTiers(roll)==2;
    }
    check(doubles==25 && stats.directPower(100,24)==200,"125 percent tiers");
    stats.apply(U::Rend);
    stats.apply(U::Desperate);
    stats.hp=50;
    check(std::abs(stats.directPower(100,25)-207.4)<.001,"half HP bonus");
    stats.heal(1);
    check(stats.directPower(100,25)==170,"above half stops bonus");
    stats.apply(U::Corrosion);
    stats.apply(U::Spread);
    stats.equip(WeaponId::ThousandEyes);
    stats.hp=50;
    Combat volley;
    Bow bow;
    bow.attack({0,0},{1,0},volley,stats,24);
    stats.heal(50);
    stats.equip(WeaponId::BoneBow);
    check(volley.arrows.size()==4 && volley.arrows[0].damage==67 &&
          volley.arrows[1].damage==67 && volley.arrows[2].damage==67 &&
          volley.arrows[3].damage==37 && volley.arrows[3].effects.corrosion==1,
          "shared crit, half HP snapshot, 55 percent bonus arrow");

    RunStats melee;
    melee.hp=50;
    melee.apply(U::Desperate);
    melee.apply(U::Leech);
    melee.apply(U::Leech);
    melee.apply(U::Corrosion);
    Combat group;
    for (int i=0;i<2;++i) group.enemies.push_back(std::make_unique<Chaser>(Vector2{30,float(i)}));
    Sword sword;
    sword.attack({0,0},{1,0},group,melee,99);
    check(melee.hp==52 && group.enemies[0]->hp==180-37 && group.enemies[1]->hp==180-37 &&
          group.enemies[1]->corrosion.damage==2,"same swing retains low bonus after healing");
    sword.tick(1);
    sword.attack({0,0},{1,0},group,melee,99);
    check(group.enemies[0]->hp==180-37-30,"next swing loses low bonus");

    Player p;
    p.takeHit(80);
    p.upgrade(U::Leech);
    p.upgrade(U::Leech);
    p.upgrade(U::Contract);
    Combat c;
    auto strike=[&](int remaining) {
        c.enemies.push_back(std::make_unique<Chaser>(p.position()));
        auto& victim=*c.enemies.back();
        victim.takeDamage(victim.hp-remaining);
        c.arrows.push_back({p.position(),{1,0},100,0,playerId,{p.attributes().leechPercent(),0}});
        c.update(0,p);
    };
    strike(12);
    check(p.health()==20 && p.attributes().leechHundredths==48,"no overkill leech");
    strike(13);
    check(p.health()==21 && !p.attributes().leechHundredths,"fraction carried");
    p.onClear();
    check(p.health()==31,"contract separate from leech");
    p.upgrade(U::Alchemist);
    p.upgrade(U::Alchemist);
    check(p.attributes().potions==3 && p.attributes().potionPower()==59,"alchemist stacks");
    p.drinkPotion();
    strike(12);
    p.drinkPotion();
    check(p.health()==100 && !p.attributes().leechHundredths,"full HP clears fractional healing");
    strike(80);
    check(!p.attributes().leechHundredths,"full HP stores nothing");
}

void corrosionAndBursts() {
    using U=Upgrade;
    Room g(22);
    g.start();
    pressAt(g,{1102,420});
    g.combat.enemies.resize(1);
    auto& c=g.combat;
    auto& e=*c.enemies.front();
    g.player.upgrade(U::Corrosion);
    g.player.upgrade(U::Leech);
    g.player.upgrade(U::BloodBurst);
    e.takeDamage(e.hp-9);
    c.arrows.push_back({e.center,{1,0},1,0,playerId,{0,2}});
    tick(g);
    auto advance=[&](int n) {
        for (int i=0;i<n;++i) g.update(.05f,{},{},false,false,false);
    };
    advance(8);
    g.pauseOrResume();
    advance(20);
    g.pauseOrResume();
    c.arrows.push_back({e.center,{1,0},1,0,playerId,{0,1}});
    tick(g);
    advance(2);
    check(e.hp==5 && e.corrosion.damage==2,"refresh retains next tick and stronger damage");
    advance(29);
    check(g.locked() && e.hp==1,"alive before fourth tick");
    advance(1);
    check(!g.locked() && g.currentRoom().cleared && g.kills==1 && g.experience.xp==10,
          "corrosion finishes and opens doors");

    g.start();
    pressAt(g,{1102,420});
    g.combat.enemies.resize(1);
    g.player.upgrade(U::BloodBurst);
    g.player.upgrade(U::Leech);
    g.player.upgrade(U::Corrosion);
    advance(16);
    g.player.takeHit(50);
    c.enemies.front()->center={300,300};
    c.enemies.front()->takeDamage(999);
    auto add=[&](float x,int hp) {
        c.enemies.push_back(std::make_unique<Chaser>(Vector2{x,300}));
        c.enemies.back()->takeDamage(c.enemies.back()->hp-hp);
    };
    add(300,0);
    add(405,36);
    add(510,90);
    tick(g);
    check(c.blasts.size()==2 && c.blasts.front().source==DamageSource::BloodBurst,"blood pulse per kill");
    check(c.enemies.size()==1 && c.enemies.front()->hp==90 && !c.enemies.front()->corrosion.damage &&
          g.kills==3 && g.experience.xp==30 && g.player.health()==50 &&
          !g.player.attributes().leechHundredths,"two blasts, no recursion, leech or status");
    tick(g);
    check(g.kills==3 && g.experience.xp==30,"blast kills credited once");

    g.start();
    pressAt(g,{1102,420});
    g.combat.enemies.resize(1);
    g.player.upgrade(U::Contract);
    g.player.upgrade(U::BloodBurst);
    advance(16);
    c.enemies.front()->center={300,300};
    c.enemies.front()->takeDamage(999);
    add(350,18);
    g.player.takeHit(999);
    tick(g);
    check(g.screen==Screen::Defeat && g.kills==2 && g.player.health()==0 &&
          !g.currentRoom().cleared,"no resurrection on blast clear");
}

void mixedDeaths() {
    Room g(2);
    g.start();
    pressAt(g,{1102,420});
    g.combat.enemies.resize(1);
    auto& enemies=g.combat.enemies;
    // Test-only mixed encounter in a normal room: 10 + 30 + 100 XP.
    enemies.push_back(std::make_unique<Elite>(Balance::spawnPoints[0],Elite::Type::Hound));
    enemies.push_back(std::make_unique<Boss>(g.player.position()));
    for (auto& enemy : enemies) {
        check(enemy->takeDamage(enemy->hp).killed,"first lethal hit");
        check(!enemy->takeDamage(1).killed,"repeat hit ignored");
    }
    tick(g);
    check(g.kills==3 && enemies.empty() && g.currentRoom().cleared,"one batch clear");
    check(g.screen==Screen::LevelUp && g.experience.level==3 && g.experience.xp==50 &&
          g.experience.pending==2,"XP per victim, two pending upgrades");
    g.pauseOrResume();
    tick(g);
    check(g.kills==3 && g.experience.xp==50 && g.experience.pending==2,"no duplicate settlement");
    g.openLevelUp();
    g.choose(0);
    g.choose(1);
    check(g.screen==Screen::Battle && !g.experience.pending,"return after mixed kills");
}

void orphanShot() {
    Room g(2);
    g.start();
    pressAt(g,{1102,420});
    g.combat.enemies.resize(1);
    auto& enemies=g.combat.enemies;
    const auto survivor=enemies.front()->id;
    for (int i=0;i<15;++i) g.update(.05f,{},{},false,false,false);
    // Put the shooter first so removing it moves the other enemy into its slot.
    enemies.insert(enemies.begin(),std::make_unique<Shooter>(Vector2{160,420}));
    const auto source=enemies.front()->id;
    auto& shots=g.combat.shots;
    enemies.front()->update(Balance::trackTime,g.player,shots);
    enemies.front()->update(Balance::lockTime,g.player,shots);
    check(source!=survivor && shots.at(0).attacker==source,"shooter identity");
    enemies.front()->takeDamage(1000);
    tick(g);
    check(g.locked() && g.kills==1 && enemies.size()==1 && enemies.front()->id==survivor &&
          shots.at(0).attacker==source,"shot outlives owner after compaction");
    g.pauseOrResume();
    g.update(.05f,{},{},false,false,false);
    check(shots.at(0).center.x==160,"paused shot");
    g.pauseOrResume();
    for (int i=0;i<10;++i) g.update(.05f,{},{},false,false,false);
    check(shots.empty() && g.player.health()==90 && enemies.front()->hp==144 &&
          g.experience.xp==10,"orphan shot still hits player once");
}

void leveling() {
    Room g(2);
    g.start();
    g.experience.gain(30);
    pressAt(g,{1102,420});
    g.combat.enemies.resize(1);
    g.combat.enemies.push_back(std::make_unique<Shooter>(Balance::spawnPoints[2]));
    g.combat.enemies.front()->takeDamage(999);
    tick(g);
    check(g.screen==Screen::LevelUp && g.experience.pending==1 && g.locked(),"mid-combat level");
    float timer=g.combat.enemies.front()->timer;
    for (int i=0;i<30;++i) g.update(.05f,{1,0},{},true,true,true);
    check(g.combat.enemies.front()->timer==timer && g.combat.shots.empty() &&
          g.player.isInvincible() && !g.player.rolling(),"frozen combat");
    g.pauseOrResume();
    check(g.screen==Screen::Battle && g.experience.pending==1,"defer level");
    g.openLevelUp();
    g.choose(3);
    auto first=g.offers()[0];
    g.choose(0);
    check(g.player.attributes().layers(first)==1 && g.experience.pending==0 && g.locked(),"reopen level");
    g.combat.enemies.front()->takeDamage(999);
    tick(g);
    check(g.experience.xp==10 && g.screen==Screen::Battle,"clear without extra XP");
    g.start();
    g.experience.gain(100);
    g.openLevelUp();
    check(g.experience.level==3 && g.experience.xp==10 && g.experience.pending==2,"level overflow");
    auto second=g.offers()[1];
    g.choose(1);
    check(g.screen==Screen::LevelUp && g.player.attributes().layers(second)==1,"queued choice");
    auto last=g.offers()[2];
    auto target=g.masteryTarget();
    auto count=[&]{ return target ? g.player.instance(target)->level : g.player.attributes().layers(last); };
    int old=count();
    g.choose(2);
    check(g.screen==Screen::Battle && count()==old+1 && !g.experience.pending,"last choice");
    for (int i=0;i<1000;++i) g.experience.gain(g.experience.required());
    check(g.experience.level==1003 && g.experience.pending==1000,"no design cap");
    g.start();
    check(!g.experience.xp && g.experience.level==1 && !g.experience.pending && g.player.health()==100,"reset");
#ifndef NDEBUG
    g.testBoss(10);
    clearGuards(g);
    g.combat.enemies.at(0)->takeDamage(g.combat.enemies.at(0)->hp);
    tick(g);
    check(g.experience.level==3 && g.experience.xp==40 && g.screen==Screen::LevelUp,"final boss XP");
    g.pauseOrResume();
    check(g.screen==Screen::Victory,"victory after deferring");
    g.openLevelUp();
    g.choose(2);
    g.choose(2);
    g.openLevelUp();
    check(g.screen==Screen::Victory && g.player.health()==g.player.attributes().maxHp && g.kills==4 &&
          !g.experience.pending && g.experience.xp==40,"victory after choosing once");
#endif
}
}

int main() {
    try {
        potions();
        chests();
        cachedWeapon();
        frenzy();
        growth();
        shrine();
        sharedDraws();
        masteryDraws();
        passiveClocks();
        hunting();
        mirrors();
        combatPassives();
        corrosionAndBursts();
        mixedDeaths();
        orphanShot();
        leveling();
        std::cout << "rewards checks=" << checks << " failures=0\n";
    } catch (const std::exception& error) {
        std::cerr << "After " << checks << " checks: " << error.what() << '\n';
        return 1;
    }
}
