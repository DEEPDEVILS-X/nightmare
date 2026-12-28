#include "Room.h"
#include "Minimap.h"
#include "raymath.h"
#include <iostream>
#include <stdexcept>

namespace {
using Dungeon::Kind;
int checks = 0;
void check(bool ok, const char* reason) {
    if (!ok) throw std::runtime_error(reason);
    assert(ok);
    ++checks;
}

void tick(Room& g, bool use=false, Vector2 movement={}, float dt=0) {
    g.update(dt,movement,Balance::playerSpawn,false,false,false,true,use);
}

// Place the player at the actual door, then use the same E path as the game.
void go(Room& g, int target) {
    constexpr Vector2 doors[]={{560,18},{1102,420},{560,822},{18,420}};
    int d=0;
    while (d<4 && g.currentRoom().neighbors[d]!=target) ++d;
    check(d<4,"missing route");
    g.player.enterRoom(doors[d],false);
    tick(g);
    check(g.nearbyDoor()==d,"door not available");
    tick(g,true);
    check(g.currentRoom().id==target && g.screen==Screen::Battle,"door destination");
}

struct Totals { int rooms=0, ordinary=0, elites=0, bosses=0, kills=0; };

void visit(Room& g, Totals& totals, bool full) {
    const auto& r=g.currentRoom();
    int n=g.floorNumber;
    ++totals.rooms;
    tick(g);
    check(g.screen==Screen::Battle && r.visited && !r.cleared,"premature settlement");
    check((g.liveBoss()!=nullptr)==(r.kind==Kind::Boss),"boss visibility");
    int count=int(g.combat.enemies.size());
    if (r.kind==Kind::Battle) {
        ++totals.ordinary;
        check(count>=(n<=2 ? 1 : 2) && count<=(n<=2 ? 2 : n<=5 ? 3 : 4),"ordinary count");
    } else if (r.kind==Kind::Elite) {
        ++totals.elites;
        check((n==4 || n==6 || n==8) && count==2,"temporary elite");
    } else if (r.kind==Kind::Boss) {
        ++totals.bosses;
        check((n==5 || n==10) && count==1 && !g.hasStairs(),"boss room");
        check(g.liveBoss()->hp==(n==5 ? 360 : 680) && g.liveBoss()->maxHp==g.liveBoss()->hp,"boss hp");
        int back=0;
        while (back<4 && r.neighbors[back]<0) ++back;
        constexpr Vector2 doors[]={{560,18},{1102,420},{560,822},{18,420}};
        check(back<4,"boss door");
        g.player.enterRoom(doors[back],false);
        tick(g,true);
        check(g.nearbyDoor()==Dungeon::noRoom && g.currentRoom().id==r.id,"cannot retreat mid-fight");
    } else {
        check(!count && !g.locked() && g.kills==totals.kills,"safe room");
        if (r.kind==Kind::Chest || r.kind==Kind::Shrine) {
            g.player.enterRoom(Balance::playerSpawn,false);
            tick(g,true);
            if (r.kind==Kind::Shrine) {
                check(g.screen==Screen::Reward && !r.claimed && !g.offers().empty(),"shrine preview");
                g.choose(0);
                check(r.claimed && g.screen==Screen::Battle,"shrine claimed");
            } else {
                check(g.screen==Screen::Chest && !r.claimed && !g.offers().empty(),"chest");
                g.choose(int(g.offers().size())-1);
                check(r.claimed && g.screen==Screen::Battle,"chest claimed");
            }
        }
    }
    if (count>0) {
        check(g.locked(),"missing lock");
        int ranged=0;
        for (const auto& e : g.combat.enemies) {
            if (e->ranged) ++ranged;
            check(Balance::insideRoom(e->center,e->hitRadius),"spawn out of bounds");
            for (const auto& other : g.combat.enemies) if (other!=e)
                check(Vector2Distance(e->center,other->center)>e->hitRadius+other->hitRadius,"spawn overlap");
            e->takeDamage(999);
        }
        check(ranged<=2,"ranged cap");
        Experience expected=g.experience;
        expected.gain(count*(r.kind==Kind::Elite ? 30 : r.kind==Kind::Boss ? 100 : 10));
        totals.kills+=count;
        tick(g);
        check(g.experience.level==expected.level && g.experience.xp==expected.xp &&
              g.experience.pending==expected.pending,"experience by enemy type");
        while (g.screen==Screen::LevelUp) {
            check(g.experience.pending>0 && g.offers().size()==3,"level options");
            g.choose(0);
        }
        check(!g.locked() && !g.liveBoss() && r.cleared && g.kills==totals.kills,"clear once");
        if (r.kind==Kind::Boss && n==10) {
            check(g.screen==Screen::Victory && !g.hasStairs(),"final victory");
            return;
        }
        check(g.screen==Screen::Battle,"keep exploring after combat");
    }

    // Finish branches first so the final fight really is the last room.
    if (full) for (int next : r.neighbors) {
        if (next<0 || next==r.nextOnMainPath || g.currentFloor().rooms.at(next).visited) continue;
        go(g,next);
        visit(g,totals,true);
        go(g,r.id);
        check(!g.locked() && g.combat.enemies.empty() && g.kills==totals.kills,"backtrack");
    }
    if (r.nextOnMainPath>=0) {
        go(g,r.nextOnMainPath);
        visit(g,totals,full);
    }
}

void descend(Room& g, bool full) {
    int n=g.floorNumber;
    check(g.hasStairs() && g.screen==Screen::Battle,"missing stairs");
    check(g.pendingElite()==(!full && (n==4 || n==6 || n==8)),"elite warning");
    if (n==5) {
        int id=g.currentRoom().id;
        check(Minimap::build(g).cells.at(id).icon==Kind::Stairs,"boss stairs on map");
        go(g,id-1);
        go(g,id);
        check(!g.locked() && !g.liveBoss() && g.hasStairs(),"mid boss stays dead");
    }
    g.player.enterRoom(Balance::playerSpawn,false);
    tick(g);
    if (!full) {
        tick(g,true);
        tick(g,true);
        check(g.confirming() && g.floorNumber==n,"hold E cannot descend");
        tick(g,true,{},.05f);
        check(g.gateOpening()>0,"gate opens while confirming");
        g.pauseOrResume();
        check(!g.confirming() && g.gateOpening()==0 && g.screen==Screen::Battle,"escape cancel");
        tick(g);
        tick(g,true);
        for (int i=0;i<5;++i) tick(g,false,{1,0},.05f);
        check(!g.confirming() && g.gateOpening()==0 && !g.nearObject(),"walk away cancel");
        g.player.enterRoom(Balance::playerSpawn,false);
        tick(g,true);
        check(g.confirming(),"repeat prompt");
        tick(g);
    }
    if (n==1) {
        g.player.switchWeapon();
        g.player.upgrade(Upgrade::Damage);
        g.player.attack(g.combat);
        g.player.update(.01f,{1,0},{900,420},true);
    }
    const int kills=g.kills;
    const auto stats=g.player.attributes();
    const auto progress=g.experience;
    float remaining=g.player.cooldown();
    tick(g,true);
    check(g.screen==Screen::Descending && g.floorNumber==n,"no instant floor skip");
    for (int i=0;i<6;++i) tick(g,true,{},.05f);
    check(g.gateOpening()>0 && g.gateOpening()<1,"mouth partially open");
    for (int i=0;i<7;++i) tick(g,true,{},.05f);
    check(g.gateOpening()==1 && g.floorNumber==n,"open gate held before travel");
    for (int i=0;i<6 && g.screen==Screen::Descending;++i) tick(g,true,{},.05f);
    check(g.gateOpening()==0,"reset gate");
    check(g.floorNumber==n+1 && g.currentRoom().id==0 && g.visitedCount()==1 &&
          !g.confirming() && !g.locked() && g.screen==Screen::Battle,"next safe entrance");
    check(g.player.attributes().meleeId==stats.meleeId && g.player.attributes().rangedId==stats.rangedId,
          "equipment across floors");
    check(g.kills==kills && g.player.health()==stats.hp && g.player.attributes().ranged().damage==stats.ranged().damage &&
          g.player.attributes().stacks==stats.stacks && g.player.attributes().melee().damage==stats.melee().damage &&
          g.player.attributes().potions==stats.potions && g.player.attributes().whetstones==stats.whetstones &&
          g.player.attributes().frenzyRooms==stats.frenzyRooms &&
          g.experience.level==progress.level && g.experience.xp==progress.xp &&
          g.player.usingBow() && !g.player.rolling() && g.player.cooldown()==remaining,"floor inheritance");
    check(g.combat.arrows.empty() && g.combat.shots.empty() && !g.combat.slashLeft,"transient cleanup");
    if (n==1) {
        g.player.attack(g.combat);
        check(g.combat.arrows.empty() && remaining>0,"weapon and roll timers");
    }
}

void run(bool full) {
    Room g(123);
    g.start();
    g.player.takeHit();
    Totals totals;
    for (int n=1;n<=10;++n) {
        check(g.floorNumber==n && g.visitedCount()==1 && !g.liveBoss(),"floor entry");
        visit(g,totals,full);
        if (full) check(g.visitedCount()==g.roomCount(),"full exploration");
        if (n<10) descend(g,full);
    }
    check(g.screen==Screen::Victory && totals.bosses==2 && totals.ordinary==(full ? 37 : 28) &&
          totals.elites==(full ? 3 : 0) && totals.rooms==(full ? 80 : 48),"route totals");
    g.start();
    check(g.floorNumber==1 && g.kills==0 && g.player.health()==100 && g.experience.level==1 && !g.experience.xp && !g.player.usingBow() &&
          g.player.attributes().meleeId==WeaponId::Rapier && g.player.attributes().rangedId==WeaponId::BoneBow &&
          g.player.attributes().ranged().damage==18 && g.player.attributes().potions==1 && g.player.cooldown()==0 && g.visitedCount()==1 &&
          !g.confirming() && !g.locked() && g.screen==Screen::Battle,"fresh run");
}
}

int main() {
    try {
        run(false);
        run(true);
#ifndef NDEBUG
        Room g(7);
        g.testBoss(10);
        for (int i=0;i<16;++i) tick(g,false,{},.05f);
        g.player.takeHit(999);
        g.combat.enemies.at(0)->takeDamage(999);
        tick(g);
        check(g.screen==Screen::Defeat && !g.currentRoom().cleared && !g.liveBoss(),"death before victory");
        g.start();
        check(g.floorNumber==1 && !g.locked() && g.player.health()==100 && g.kills==0,"retry after death");
#endif
        std::cout << "run checks=" << checks << " main=48 full=80 fights=42 failures=0\n";
    } catch (const std::exception& e) {
        std::cerr << "After " << checks << " checks: " << e.what() << '\n';
        return 1;
    }
}
