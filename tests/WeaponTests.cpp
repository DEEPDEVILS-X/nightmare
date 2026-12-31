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
    check(s.melee().damage==38,"W01 with I02 and B01");
    s.apply(U::Scythe);
    check(s.melee().damage==52 && s.ranged().damage==26,"W03 with same bonuses");
    s.apply(U::Frenzy);
    s.apply(U::Damage);

    s.apply(U::Reach);
    s.apply(U::Spread);
    s.apply(U::Crossbow);
    auto m=s.melee(), r=s.ranged();
    check(m.damage==66 && m.reach==126 && m.angle==140 && near(m.interval,.68f),"W03 effective");
    check(r.damage==36 && r.arrows==2 && r.speed==740 && near(r.interval,.23f),"W04 effective");
    s.onClear();
    check(s.melee().damage==66 && s.ranged().damage==36,"first fight");
    s.onClear();
    check(s.melee().damage==56 && s.ranged().damage==26,"expire temporary damage");
    check(s.apply(U::Scythe) && s.apply(U::Crossbow),"duplicates allowed");
    s.equip(W::HeavyBlade);
    s.equip(W::ThousandEyes);
    auto preview=s;
    check(preview.apply(U::Scythe) && preview.apply(U::Crossbow),"ordinary gear after elite");
    m=s.melee();
    check(m.damage==70 && m.reach==134 && m.angle==130 && near(m.interval,.55f),"W05 effective");
    check(s.ranged().damage==35 && s.ranged().arrows==4,"W06 permanent bonuses");
}

void fight() {
    Player p;
    Combat c;
    auto tick=[&](int n){while (n--) p.update(.05f,{}, {900,420},false);};
    p.attack(c);
    p.upgrade(U::Scythe);
    p.switchWeapon();
    tick(8);
    p.attack(c);
    check(c.arrows.empty() && near(p.collection(false)[0].weapon->remaining(),.05f),
          "shared interval and inactive weapon tick");
    tick(1);
    p.attack(c);
    p.upgrade(U::Crossbow);
    p.upgrade(U::Frenzy);
    p.attack(c);
    p.switchWeapon();
    p.attack(c);
    check(c.slashArc==100 && c.slashRadius==90 && c.arrows.size()==1,"pickup and Q do not bypass cooldown");
    c.update(.05f,p);
    const auto& old=c.arrows.front();
    check(old.damage==18 && old.speed==600 && old.direction.x==1 &&
          near(old.tip.x,Balance::playerSpawn.x+30),"old arrow snapshot");
    tick(6);
    p.switchWeapon();
    p.attack(c);
    check(c.arrows.size()==1,"bow still cooling");
    tick(1);
    p.attack(c);
    check(c.arrows.size()==2 && c.arrows.back().speed==740 && c.arrows.back().damage==24,"crossbow ready");
    p.switchWeapon();
    tick(4);
    p.attack(c);
    check(c.slashArc==100,"crossbow interval blocks melee");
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
        float angle=i<3 ? (i-1)*8.f : (i==3 ? -16.f : 16.f)/1.12f;
        check(near(std::atan2(a.direction.y,a.direction.x)*RAD2DEG,angle) &&
              a.damage==(i<3 ? 23 : 13) && a.speed==660,"native and bonus arrows");
    }
    c.update(.01f,player);
    check(c.enemies[0]->hp==302-95 && c.arrows.empty(),"five point blank hits");
    s.apply(U::Spread);
    bow.tick(1);
    bow.attack(p,{1,0},c,s);
    float first=c.arrows.back().direction.y;
    c.arrows.clear();
    bow.tick(1);
    bow.attack(p,{1,0},c,s);
    check(first*c.arrows.back().direction.y<0,"odd extra switches sides");
    s.apply(U::Spread);
    c.arrows.clear();
    bow.tick(1);
    bow.attack(p,{1,0},c,s);
    check(c.arrows.size()==7,"no five arrow cap");
}

void rapidFire() {
    for (int fps : {30,60,144}) {
        Player p;
        Combat c;
        p.switchWeapon();
        for (int i=0;i<100;++i) p.upgrade(U::Haste);
        for (int i=0;i<fps;++i) {
            p.update(1.f/fps,{},{900,420},false);
            p.attack(c);
        }
        check(c.arrows.size()==1+int((fps-1.)/fps*16/.35),"held attack keeps fractional time");
        for (int i=0;i<fps;++i) p.update(1.f/fps,{},{900,420},false);
        auto count=c.arrows.size();
        p.attack(c);
        check(c.arrows.size()==count+1,"idle does not bank shots");
    }
}

void press(Room& g,Vector2 pos) {
    g.player.enterRoom(pos,false);
    for (bool down : {false,true}) g.update(0,{},{},false,false,false,true,down);
}

void collection() {
    Room g(42);
    g.start();
    auto& p=g.player;
    auto input=[&](bool q,bool c,bool attack=false,bool roll=false) {
        g.update(0,{},{900,420},roll,q,attack,true,false,false,c);
    };
    input(false,true);
    check(p.activeId()==W::Rapier && p.cursor(false)==0,"single C");
    p.upgrade(U::Scythe);
    p.upgrade(U::Crossbow);
    p.upgrade(U::ThousandEyes);
    input(false,true);
    input(true,false);
    input(false,true);
    check(p.activeId()==W::Rapier,"start sequence");
    for (auto expected : {W::Scythe,W::BoneBow,W::Crossbow,W::ThousandEyes,W::Scythe,W::ThousandEyes,W::BoneBow}) {
        bool q=Balance::baseWeapon(expected).ranged()!=p.usingBow();
        input(q,!q);
        check(p.activeId()==expected,"independent Q/C sequence");
    }
    input(true,true,true);
    check(p.activeId()==W::Scythe && g.combat.slashArc==140,"Q wins before attack");
    input(false,true,true);
    check(p.activeId()==W::Rapier && g.combat.slashArc==140,"C cannot clear shared interval");
    p.upgrade(U::HeavyBlade);
    for (int i=0;i<20;++i) check(p.upgrade(U::Scythe),"duplicate pickup");
    check(p.collection(false).size()==23 && p.collection(false)[2].type==W::HeavyBlade,
          "unlimited ordinary after elite");
    for (std::size_t i=3;i<23;++i) {
        auto& item=p.collection(false)[i];
        check(item.number>p.collection(false)[i-1].number && item.level==0 &&
              item.weapon->remaining()==0,"distinct same-name instances");
    }
    check(near(p.collection(false)[1].weapon->remaining(),.68f),"original cooldown after expansion");
    auto number=p.current(false).number;
    press(g,{1102,420});
    check(g.locked() && p.current(false).number==number && near(p.attackDelay(),.68f),"room inheritance");
    for (int i=0;i<14;++i) g.update(.05f,{},{900,420},false,false,false);
    input(true,false,true,true);
    check(p.rolling() && p.usingBow() && g.combat.arrows.empty(),"roll permits switch only");
    input(false,true,true);
    check(p.activeId()==W::Crossbow && g.combat.arrows.empty(),"cycle while rolling");
    for (auto state : {Screen::Paused,Screen::LevelUp,Screen::Chest,Screen::Reward,Screen::Descending,
                       Screen::Defeat,Screen::Victory,Screen::Title}) {
        g.screen=state;
        input(true,false);
        input(false,true);
        check(p.activeId()==W::Crossbow && p.cursor(true)==1,"no input outside play");
    }
    g.start();
    check(p.collection(false).size()==1 && p.collection(true).size()==1 && p.current(false).number==1 &&
          p.current(true).number==2 && p.activeId()==W::Rapier && !p.attackDelay(),"new run resets collection");
    input(true,true);
    p.upgrade(U::Crossbow);
    input(false,true,true);
    check(p.activeId()==W::BoneBow && g.combat.arrows.at(0).damage==18,"C before attack");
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
        if (seed<2) g.player.cycleWeapon();
        auto original=g.player.attributes();
        press(g,Balance::playerSpawn);
        auto choices=g.offers();
        check(choices.size()==2 && choices[0]==U::Potion &&
              (choices[1]==U::Scythe || choices[1]==U::Crossbow),"ordinary chest");
        bool scythe=choices[1]==U::Scythe;
        if (seed<2) check(scythe==(seed==1),"stored weapon filtered even when inactive");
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
        auto acquired=scythe ? W::Scythe : W::Crossbow;
        check(g.player.activeId()==acquired,"equip immediately");
        g.player.switchWeapon();
        check(g.player.activeId()==(scythe ? actual.rangedId : actual.meleeId),"Q other memory");
        g.player.switchWeapon();
        check(g.player.activeId()==acquired,"Q return");
        g.player.cycleWeapon();
        check(g.player.activeId()==(scythe ? W::Rapier : W::BoneBow),"original retained");
    }
    check(foundScythe && foundCrossbow,"both ordinary weapons available");
}
}

int main() {
    try {
        collection();
        rapidFire();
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
