#include "Room.h"
#include "raymath.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
using W = WeaponId;
using U = Upgrade;
int checks=0;
void check(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
    assert(ok);
    ++checks;
}
bool near(float a,float b) { return std::abs(a-b)<.001f; }

void gear() {
    RunStats s;
    s.apply(U::Whetstone);
    s.apply(U::Damage);
    check(s.melee().damage==39,"W01 with I02 and B01");
    s.apply(U::Scythe);
    check(s.melee().damage==53 && s.ranged().damage==27,"W03 with same bonuses");
    s.apply(U::Frenzy);
    s.apply(U::SwordPower);
    s.apply(U::ArrowPower);
    s.apply(U::Reach);
    s.apply(U::Spread);
    s.apply(U::Crossbow);
    auto m=s.melee(), r=s.ranged();
    check(m.damage==66 && m.reach==127 && m.angle==140 && near(m.interval,.68f),"W03 effective");
    check(r.damage==35 && r.arrows==2 && r.speed==740 && near(r.interval,.23f),"W04 effective");
    s.onClear();
    check(s.melee().damage==66 && s.ranged().damage==35,"first fight");
    s.onClear();
    check(s.melee().damage==56 && s.ranged().damage==25,"expire temporary damage");
    check(!s.apply(U::Scythe) && !s.apply(U::Crossbow),"no duplicates");
    s.equip(W::HeavyBlade);
    s.equip(W::ThousandEyes);
    check(!s.apply(U::Scythe) && !s.apply(U::Crossbow),"no elite downgrade");
    m=s.melee();
    check(m.damage==70 && m.reach==135 && m.angle==130 && near(m.interval,.55f),"W05 effective");
    check(s.ranged().damage==34 && s.ranged().arrows==4,"W06 permanent bonuses");
}

void fight() {
    Player p;
    Combat c;
    p.attack(c);
    p.upgrade(U::Scythe);
    p.switchWeapon();
    p.attack(c);
    p.upgrade(U::Crossbow);
    p.upgrade(U::Frenzy);
    p.attack(c);
    p.switchWeapon();
    p.attack(c);
    check(c.slashArc==100 && c.slashRadius==90 && c.arrows.size()==1,"both slots keep cooldown");
    c.update(.05f,p);
    const auto& old=c.arrows.front();
    check(old.damage==18 && old.speed==600 && old.direction.x==1 &&
          near(old.tip.x,Balance::playerSpawn.x+30),"old arrow snapshot");
    auto tick=[&](int n){while (n--) p.update(.05f,{}, {900,420},false);};
    tick(6);
    p.switchWeapon();
    p.attack(c);
    check(c.arrows.size()==1,"bow still cooling");
    tick(1);
    p.attack(c);
    check(c.arrows.size()==2 && c.arrows.back().speed==740 && c.arrows.back().damage==24,"crossbow ready");
    p.switchWeapon();
    tick(1);
    p.attack(c);
    check(c.slashArc==100,"melee cooldown independent");
    tick(1);
    auto target=[&](float distance,float degrees) {
        auto point=Vector2Add(p.position(),Vector2Rotate({distance,0},degrees*DEG2RAD));
        c.enemies.push_back(std::make_unique<Chaser>(point));
    };
    target(110,65);
    target(80,-71);
    target(113,0);
    p.attack(c);
    check(c.slashArc==140 && c.slashRadius==112 && c.enemies[0]->hp==36 &&
          c.enemies[1]->hp==90 && c.enemies[2]->hp==90,"scythe arc, radius and damage");
    tick(13);
    p.attack(c);
    check(c.enemies[0]->hp==36,"scythe cooldown");
    tick(1);
    p.attack(c);
    check(c.enemies[0]->hp==0,"next scythe attack");
}

void elite() {
    RunStats s;
    s.equip(W::HeavyBlade);
    s.equip(W::ThousandEyes);
    s.apply(U::Spread);
    s.apply(U::Spread);
    Combat c;
    Player player;
    auto p=player.position();
    c.enemies.push_back(std::make_unique<Boss>(p,Vector2Add(p,{25,0}),360));
    Sword sword;
    sword.attack(p,{1,0},c,s);
    check(c.slashArc==130 && c.slashRadius==120 && c.enemies[0]->hp==302,"heavy blade attack");
    Bow bow;
    bow.attack(p,{1,0},c,s);
    check(c.arrows.size()==5 && near(s.ranged().interval,.43f),"five arrows");
    for (int i=0;i<5;++i) {
        auto a=c.arrows.at(i);
        check(near(std::atan2(a.direction.y,a.direction.x)*RAD2DEG,(i-2)*8.f) &&
              a.damage==23 && a.speed==660,"W06 fan");
    }
    c.update(.01f,player);
    check(c.enemies[0]->hp==302-115 && c.arrows.empty(),"five point blank hits");
}

void press(Room& g,Vector2 pos) {
    g.player.enterRoom(pos,false);
    for (bool down : {false,true}) g.update(0,{},{},false,false,false,true,down);
}

void chests() {
    bool foundScythe=false,foundCrossbow=false;
    for (int seed=0;seed<32;++seed) {
        Room g(seed);
        g.start();
        press(g,{1102,420});
        g.combat.enemies.at(0)->takeDamage(999);
        g.update(0,{},{},false,false,false);
        press(g,{560,18});
        g.player.upgrade(U::Damage);
        g.player.upgrade(U::Whetstone);
        g.player.upgrade(U::Frenzy);
        if (seed==0) g.player.upgrade(U::Scythe);
        if (seed==1) g.player.upgrade(U::Crossbow);
        auto original=g.player.attributes();
        press(g,Balance::playerSpawn);
        auto choices=g.offers();
        check(choices.size()==2 && choices[0]==U::Potion &&
              (choices[1]==U::Scythe || choices[1]==U::Crossbow),"ordinary chest");
        bool scythe=choices[1]==U::Scythe;
        if (seed>1) {
            foundScythe |= scythe;
            foundCrossbow |= !scythe;
        }
        auto preview=original;
        check(preview.apply(choices[1]),"valid swap");
        g.pauseOrResume();
        const auto& actual=g.player.attributes();
        check(actual.meleeId==original.meleeId && actual.rangedId==original.rangedId,"cancel keeps both");
        press(g,Balance::playerSpawn);
        check(g.offers()==choices,"reopen same");
        g.choose(1);
        check(g.currentRoom().claimed && actual.meleeId==preview.meleeId &&
              actual.rangedId==preview.rangedId && actual.melee().damage==preview.melee().damage &&
              actual.ranged().damage==preview.ranged().damage && actual.potions==1,"preview matches");
        check(scythe ? actual.rangedId==original.rangedId : actual.meleeId==original.meleeId,"other slot");
        g.player.switchWeapon();
        check(g.player.activeId()==actual.rangedId,"Q ranged");
        g.player.switchWeapon();
        check(g.player.activeId()==actual.meleeId,"Q melee");
    }
    check(foundScythe && foundCrossbow,"both ordinary weapons available");
}
}

int main() {
    try {
        gear();
        fight();
        elite();
        chests();
        std::cout << "weapons checks=" << checks << " failures=0\n";
    } catch (const std::exception& error) {
        std::cerr << "After " << checks << " checks: " << error.what() << '\n';
        return 1;
    }
}
