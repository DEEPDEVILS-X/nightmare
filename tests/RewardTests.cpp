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

void caps() {
    RunStats s;
    constexpr int limits[]={3,4,3,3,2,4};
    for (int i=0;i<6;++i) {
        for (int j=0;j<limits[i];++j) check(s.apply(Upgrade(i)),"valid stack");
        check(!s.apply(Upgrade(i)) && s.stacks[i]==limits[i],"reject excess");
    }
    check(s.sword==45 && s.arrow==33 && s.hp==180 && s.maxHp==180,"damage and health caps");
    check(s.speed==280 && s.reach==135 && s.arrows==3 && std::abs(s.rollDelay-.6f)<.00001f,"other caps");
    Bow bow;
    Combat c;
    bow.attack({0,0},{1,0},c,s);
    check(c.arrows.size()==3 && c.arrows[1].direction.x==1 &&
          std::abs(c.arrows[0].direction.y+c.arrows[2].direction.y)<.00001f,"symmetric spread");
    for (int i=0;i<100;++i) {
        check(s.apply(Upgrade::SwordPower) && s.apply(Upgrade::ArrowPower) &&
              s.apply(Upgrade::Vitality),"independent level bonus");
    }
    check(s.sword==345 && s.arrow==233 && s.hp==1180 && s.maxHp==1180,"repeatable growth");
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
          s.sword==preview.sword && s.arrow==preview.arrow && s.speed==preview.speed &&
          s.reach==preview.reach && s.arrows==preview.arrows && s.rollDelay==preview.rollDelay,"preview matches");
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
    check(g.player.attributes().sword==33 && g.experience.pending==0 && g.locked(),"reopen level");
    g.combat.enemies.front()->takeDamage(999);
    tick(g);
    check(g.experience.xp==10 && g.screen==Screen::Battle,"clear without extra XP");
    g.start();
    g.experience.gain(100);
    g.openLevelUp();
    check(g.experience.level==3 && g.experience.xp==10 && g.experience.pending==2,"level overflow");
    g.choose(1);
    check(g.screen==Screen::LevelUp && g.player.attributes().arrow==20,"queued choice");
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
        caps();
        shrine();
        leveling();
        std::cout << "rewards checks=" << checks << " failures=0\n";
    } catch (const std::exception& error) {
        std::cerr << "After " << checks << " checks: " << error.what() << '\n';
        return 1;
    }
}
