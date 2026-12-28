#include "Room.h"
#include "Minimap.h"
#include <cmath>
#include <iostream>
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

void approach(Room& g) {
    g.start();
    for (int i=1;i<=2;++i) {
        pressAt(g,{1102,420});
        check(g.locked() && g.currentRoom().id==i,"first floor battle");
        for (auto& e : g.combat.enemies) e->takeDamage(999);
        tick(g);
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
    check(s.potions==3,"inventory cap");
    pressAt(g,{1102,420});
    drink(g);
    check(g.locked() && s.hp==65 && s.potions==2,"combat heal 35");
    g.player.upgrade(Upgrade::Heart);
    check(s.hp==90,"instant heal 25");
    check(g.player.upgrade(Upgrade::Heart) && s.hp==100 &&
          !g.player.upgrade(Upgrade::Heart),"instant clamp and full rejection");
}

void reachChest(Room& g) {
    g.start();
    pressAt(g,{1102,420});
    g.combat.enemies.at(0)->takeDamage(999);
    tick(g);
    pressAt(g,{560,18});
    check(g.currentRoom().kind==Dungeon::Kind::Chest,"chest room");
}

void chests() {
    Room g(90);
    reachChest(g);
    pressAt(g,{613,420});
    check(g.screen==Screen::Battle,"chest range");
    pressAt(g,{612,420});
    auto choices=g.offers();
    check(g.screen==Screen::Chest && choices.size()==2 && choices[0]==Upgrade::Potion &&
          choices[1]!=choices[0] && choices[1]!=Upgrade::Heart,"floor one potion and no full heal");
    g.choose(2);
    check(!g.currentRoom().claimed && g.screen==Screen::Chest,"no third item");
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
    g.player.upgrade(Upgrade::Scythe);
    g.player.upgrade(Upgrade::Crossbow);
    for (int i=0;i<3;++i) g.player.upgrade(Upgrade::Whetstone);
    check(!g.player.upgrade(Upgrade::Whetstone) && g.player.attributes().melee().damage==56 &&
          g.player.attributes().ranged().damage==26,"three stones");
    g.player.upgrade(Upgrade::Frenzy);
    pressAt(g,Balance::playerSpawn);
    check(g.offers().size()==1 && g.offers()[0]==Upgrade::Potion,"one valid option");
    g.choose(1);
    check(!g.currentRoom().claimed,"invalid second option");
    g.pauseOrResume();
    g.player.upgrade(Upgrade::Potion);
    g.player.upgrade(Upgrade::Potion);
    pressAt(g,Balance::playerSpawn);
    check(g.offers().size()==1 && g.offers()[0]==Upgrade::Crystal,"expired fallback");
    g.choose(0);
    g.choose(0);
    check(g.player.health()==105 && g.player.attributes().maxHp==105,"single crystal");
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
    check(g.offers().size()==2 && g.offers()[1]==Upgrade::Heart,"injured heart");
    drink(g);
    check(s.hp==90 && s.potions==1,"chest panel blocks potion");
    g.pauseOrResume();
    drink(g);
    pressAt(g,Balance::playerSpawn);
    g.choose(1);
    check(g.screen==Screen::Chest && g.offers()[1]==Upgrade::Heart && !g.currentRoom().claimed,
          "stale option rejected without reroll");
    g.choose(0);
    check(g.currentRoom().claimed && s.potions==1,"other choice still valid");
}

void frenzy() {
    Room g(24);
    reachChest(g);
    for (int i=0;i<2;++i) g.player.upgrade(Upgrade::Potion);
    for (int i=0;i<3;++i) g.player.upgrade(Upgrade::Whetstone);
    pressAt(g,Balance::playerSpawn);
    check(g.offers().size()==2 && g.offers()[0]==Upgrade::Frenzy,"frenzy offered");
    g.choose(0);
    const auto& s=g.player.attributes();
    pressAt(g,{560,822});
    pressAt(g,{1102,420});
    check(s.frenzyRooms==2 && s.melee().damage==52 && s.ranged().damage==40 && !g.player.upgrade(Upgrade::Frenzy),
          "no duplicate and no cost on revisit");
    g.combat.enemies.front()->takeDamage(999);
    tick(g);
    check(s.frenzyRooms==2,"partial combat");
    g.combat.enemies.front()->takeDamage(999);
    tick(g);
    check(s.frenzyRooms==1,"first clear");
    pressAt(g,{560,18});
    pressAt(g,{560,822});
    pressAt(g,{560,822});
    pressAt(g,Balance::playerSpawn);
    tick(g);
    tick(g,true);
    for (int i=0;i<20 && g.screen==Screen::Descending;++i) g.update(.05f,{},{},false,false,false);
    check(g.floorNumber==2 && s.frenzyRooms==1 && s.potions==3,"carry to next floor");
    pressAt(g,{560,18});
    g.player.upgrade(Upgrade::Damage);
    g.player.switchWeapon();
    g.player.attack(g.combat);
    check(g.combat.arrows.at(0).damage==45 && s.melee().damage==57,"second combat with blessing");
    for (auto& e : g.combat.enemies) e->takeDamage(999);
    tick(g);
    check(!s.frenzyRooms && s.melee().damage==47 && s.ranged().damage==35 && s.whetstones==3,"expire only temporary bonus");
}

void caps() {
    RunStats s;
    constexpr int limits[]={3,4,3,3,2,4};
    for (int i=0;i<6;++i) {
        for (int j=0;j<limits[i];++j) check(s.apply(Upgrade(i)),"valid stack");
        check(!s.apply(Upgrade(i)) && s.stacks[i]==limits[i],"reject excess");
    }
    check(s.melee().damage==45 && s.ranged().damage==33 && s.hp==180 && s.maxHp==180,"damage and health caps");
    check(s.speed==280 && s.melee().reach==135 && s.ranged().arrows==3 && std::abs(s.rollDelay-.6f)<.00001f,"other caps");
    Bow bow;
    Combat c;
    bow.attack({0,0},{1,0},c,s);
    check(c.arrows.size()==3 && c.arrows[1].direction.x==1 &&
          std::abs(c.arrows[0].direction.y+c.arrows[2].direction.y)<.00001f,"symmetric spread");
    for (int i=0;i<100;++i) {
        check(s.apply(Upgrade::SwordPower) && s.apply(Upgrade::ArrowPower) &&
              s.apply(Upgrade::Vitality),"independent level bonus");
    }
    check(s.melee().damage==345 && s.ranged().damage==233 && s.hp==1180 && s.maxHp==1180,"repeatable growth");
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
    check(other.screen==Screen::Reward && other.offers()==choices && !other.currentRoom().claimed,"recheck cap");
    for (int available=0;available<=2;++available) {
        approach(g);
        for (int i=available;i<6;++i)
            for (int j=0;j<4;++j) g.player.upgrade(Upgrade(i));
        pressAt(g,Balance::playerSpawn);
        check(int(g.offers().size())==available,"short pool");
        for (auto choice : g.offers()) check(int(choice)<available,"max filtered");
        g.choose(available);
        check(!g.currentRoom().claimed,"missing choice");
        g.pauseOrResume();
        check(g.screen==Screen::Battle,"escape empty or short pool");
    }
}

void leveling() {
    Room g(2);
    g.start();
    g.experience.gain(30);
    pressAt(g,{1102,420});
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
    g.choose(0);
    check(g.player.attributes().melee().damage==33 && g.experience.pending==0 && g.locked(),"reopen level");
    g.combat.enemies.front()->takeDamage(999);
    tick(g);
    check(g.experience.xp==10 && g.screen==Screen::Battle,"clear without extra XP");
    g.start();
    g.experience.gain(100);
    g.openLevelUp();
    check(g.experience.level==3 && g.experience.xp==10 && g.experience.pending==2,"level overflow");
    g.choose(1);
    check(g.screen==Screen::LevelUp && g.player.attributes().ranged().damage==20,"queued choice");
    g.choose(2);
    check(g.screen==Screen::Battle && g.player.health()==110 && !g.experience.pending,"last choice");
    for (int i=0;i<1000;++i) g.experience.gain(g.experience.required());
    check(g.experience.level==1003 && g.experience.pending==1000,"no design cap");
    g.start();
    check(!g.experience.xp && g.experience.level==1 && !g.experience.pending && g.player.health()==100,"reset");
#ifndef NDEBUG
    g.testBoss(10);
    g.combat.enemies.at(0)->takeDamage(999);
    tick(g);
    check(g.experience.level==3 && g.experience.xp==10 && g.screen==Screen::LevelUp,"final boss XP");
    g.pauseOrResume();
    check(g.screen==Screen::Victory,"victory after deferring");
    g.openLevelUp();
    g.choose(2);
    g.choose(2);
    check(g.screen==Screen::Victory && g.player.health()==120,"victory after choosing");
#endif
}
}

int main() {
    try {
        potions();
        chests();
        frenzy();
        caps();
        shrine();
        leveling();
        std::cout << "rewards checks=" << checks << " failures=0\n";
    } catch (const std::exception& error) {
        std::cerr << "After " << checks << " checks: " << error.what() << '\n';
        return 1;
    }
}
