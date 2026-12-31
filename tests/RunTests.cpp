#include "Room.h"
#include "Visuals.h"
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

struct Totals {
    int rooms=0, ordinary=0, elites=0, bosses=0, kills=0;
    Art::Visuals scene;
    Screen previous=Screen::Title;
    int starts=0;

    void observe(const Room& g) {
        bool started=scene.update(g,previous,g.player.health(),g.player.position(),.025f);
        previous=g.screen;
        if (started) ++starts;
        check(scene.hall==(g.currentRoom().kind==Kind::Boss),"hall only at boss");
        check(scene.roomId==g.currentRoom().id && scene.floor==g.floorNumber,"scene location");
        if (scene.eventRoom!=scene.roomId)
            check(scene.poolTime()==0 && scene.tears()<0,"no event leaking into another room");
        if (!started) return;
        switch (scene.event) {
        case Art::Event::Tears:
            check(g.currentRoom().neighbors[0]>=0 && scene.tears()>=0,"visible north gate");
            break;
        case Art::Event::Hand:
            check(g.currentRoom().kind==Kind::Battle && g.combat.slashLeft>0 && scene.poolTime()>0,"first eligible slash");
            break;
        case Art::Event::Walls:
            check(g.currentRoom().kind==Kind::Shrine && g.screen==Screen::Reward,"ordinary shrine walls");
            break;
        case Art::Event::Reflection:
            check(g.floorNumber==10 && g.screen==Screen::Victory && scene.hall,"only final victory");
            break;
        default: check(false,"invalid event");
        }
    }
};

void visit(Room& g, Totals& totals, bool full) {
    const auto& r=g.currentRoom();
    int n=g.floorNumber;
    ++totals.rooms;
    tick(g);
    check(g.screen==Screen::Battle && r.visited && !r.cleared,"premature settlement");
    check((g.liveBoss()!=nullptr)==(r.kind==Kind::Boss),"boss visibility");
    totals.observe(g);
    if (r.kind==Kind::Battle || r.kind==Kind::Entrance) {
        g.combat.slashLeft=Balance::slashDuration;
        totals.observe(g);
        g.combat.slashLeft=0;
    }
    auto before=totals.scene;
    g.pauseOrResume();
    totals.observe(g);
    check(totals.scene.eventTime==before.eventTime && totals.scene.time==before.time,"paused clocks");
    g.pauseOrResume();
    totals.observe(g);
    check(totals.scene.eventTime>=before.eventTime,"resume without replay");
    int count=int(g.combat.enemies.size());
    if (r.kind==Kind::Battle) {
        ++totals.ordinary;
        check(count>=(n<=2 ? 1 : 2) && count<=(n<=2 ? 2 : n<=5 ? 3 : 4),"ordinary count");
    } else if (r.kind==Kind::Elite) {
        ++totals.elites;
        check((n==4 || n==6 || n==8) && count==1 && g.combat.enemies[0]->elite,"single elite");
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
            totals.observe(g);
            int starts=totals.starts;
            g.pauseOrResume();
            totals.observe(g);
            tick(g);
            tick(g,true);
            totals.observe(g);
            check(totals.starts==starts,"no panel replay");
            if (totals.scene.event==Art::Event::Walls)
                check(totals.scene.eventTime==Art::Visuals::finished,"wall animation stays finished");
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
        totals.observe(g);
        check(g.experience.level==expected.level && g.experience.xp==expected.xp &&
              g.experience.pending==expected.pending,"experience by enemy type");
        while (g.screen==Screen::LevelUp) {
            check(g.experience.pending>0 && g.offers().size()==3,"level options");
            g.choose(0);
        }
        totals.observe(g);
        check(!g.locked() && !g.liveBoss() && r.cleared && g.kills==totals.kills,"clear once");
        if (r.kind==Kind::Boss && n==10) {
            check(g.screen==Screen::Victory && !g.hasStairs(),"final victory");
            return;
        }
        check(g.screen==Screen::Battle,"keep exploring after combat");
        if (r.kind==Kind::Elite) {
            g.player.enterRoom(Balance::playerSpawn,false);
            tick(g,true);
            totals.observe(g);
            check(g.choosing() && g.offers().size()==(n==6 ? 3 : 2),"elite offers");
            g.choose(0);
            check(r.claimed && g.screen==Screen::Battle,"elite claimed");
        }
    }

    // Finish branches first so the final fight really is the last room.
    if (full) for (int next : r.neighbors) {
        if (next<0 || next==r.nextOnMainPath || g.currentFloor().rooms.at(next).visited) continue;
        go(g,next);
        visit(g,totals,true);
        go(g,r.id);
        totals.observe(g);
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
        if (!g.player.usingBow()) g.player.switchWeapon();
        g.player.upgrade(Upgrade::Damage);
        g.player.attack(g.combat);
        g.player.update(.01f,{1,0},{900,420},true);
    }
    const int kills=g.kills;
    const auto stats=g.player.attributes();
    const auto progress=g.experience;
    float remaining=g.player.cooldown();
    auto delay=g.player.attackDelay();
    bool ranged=g.player.usingBow();
    auto meleeNumber=g.player.current(false).number, bowNumber=g.player.current(true).number;
    auto meleeCount=g.player.collection(false).size(), bowCount=g.player.collection(true).size();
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
          g.player.usingBow()==ranged && g.player.attackDelay()==delay &&
          g.player.current(false).number==meleeNumber && g.player.current(true).number==bowNumber &&
          g.player.collection(false).size()==meleeCount && g.player.collection(true).size()==bowCount &&
          !g.player.rolling() && g.player.cooldown()==remaining,"floor inheritance");
    check(g.combat.arrows.empty() && g.combat.shots.empty() && !g.combat.slashLeft,"transient cleanup");
    if (n==1) {
        g.player.attack(g.combat);
        check(g.combat.arrows.empty() && remaining>0,"weapon and roll timers");
    }
}

#ifndef NDEBUG
void eliteRoom(int floor,int option) {
    Room g(77);
    g.testElite(floor);
    const auto& r=g.currentRoom();
    const int rooms=g.roomCount();
    check(r.kind==Kind::Elite && g.locked() && g.combat.enemies.size()==1,"debug elite spawn");
    check(!g.nearObject() && r.chestOffers.empty() && r.shrineOffers.empty(),"no early reward");
    auto& enemy=*g.combat.enemies.front();
    check(enemy.elite && enemy.hp==enemy.maxHp && enemy.hp==(floor==4 ? 240 : floor==6 ? 300 : 420),"elite hp");
    for (int i=0;i<16;++i) tick(g,false,{},.05f);
    g.player.takeHit(25);
    enemy.takeDamage(999);
    tick(g);
    check(g.kills==1 && g.experience.xp==30 && !g.locked() && r.cleared && !r.claimed,"one kill");
    check(g.roomCount()==rooms && g.nearObject() && g.combat.shots.empty(),"reward in same room");
    auto kind=floor==6 ? Kind::Shrine : Kind::Chest;
    check(Minimap::build(g).cells.at(r.id).icon==kind,"reward icon");
    tick(g,true);
    using U=Upgrade;
    std::vector<U> expected=floor==4 ? std::vector<U>{U::HeavyBlade,U::Contract} :
                                  floor==6 ? std::vector<U>{U::FrozenTime,U::Seal} :
                                             std::vector<U>{U::ThousandEyes,U::Sacrifice};
    if (floor==6) {
        check(g.offers().size()==3 && g.rewardLayers()==2,"double altar");
        expected.push_back(g.offers().at(2));
        check(expected[2]!=U::Seal && expected[2]!=U::FrozenTime,"distinct third card");
    }
    check(g.screen==(floor==6 ? Screen::Reward : Screen::Chest) && g.offers()==expected,"fixed offers");
    g.choose(int(expected.size()));
    check(!r.claimed && g.choosing(),"invalid index");
    g.pauseOrResume();
    int parent=*std::max_element(r.neighbors.begin(),r.neighbors.end());
    go(g,parent);
    for (auto& e:g.combat.enemies) e->takeDamage(999);
    tick(g);
    while (g.screen==Screen::LevelUp) g.choose(g.offers()[0]==U::Health ? 1 : 0);
    int kills=g.kills;
    auto revisit=[&] {
        go(g,r.id);
        check(!g.locked() && g.combat.enemies.empty() && g.kills==kills,"no elite respawn");
        g.player.enterRoom(Balance::playerSpawn,false);
        tick(g);
        tick(g,true);
    };
    revisit();
    check(g.choosing() && g.offers()==expected && !r.claimed,"preserved offers");
    const auto& stats=g.player.attributes();
    check(!stats.contract && !stats.sacrifice &&
          stats.meleeId==WeaponId::Rapier && stats.rangedId==WeaponId::BoneBow,"not auto granted");
    auto before=stats;
    g.choose(option);
    g.choose(1-option);
    check(g.screen==Screen::Battle && r.claimed && stats.hp==75,"one choice and no retrospective heal");
    if (floor==4) check((stats.meleeId==WeaponId::HeavyBlade)==(option==0) && stats.contract==(option==1),"jaw chest");
    if (floor==6) {
        before.apply(expected[option]);
        before.apply(expected[option]);
        check(before.stacks==stats.stacks,"double reward once");
    }
    if (floor==8) check((stats.rangedId==WeaponId::ThousandEyes)==(option==0) && stats.sacrifice==(option==1),"sealed chest");
    go(g,parent);
    revisit();
    check(g.screen==Screen::Battle && stats.hp==75 && Minimap::build(g).cells.at(r.id).claimed,"claimed stays empty");
    g.start();
    check(!stats.contract && !stats.sacrifice && stats.maxHp==100,"restart clears buffs");
}
#endif

void run(bool full) {
    Room g(123);
    g.start();
    g.player.takeHit();
    Totals totals;
    for (int n=1;n<=10;++n) {
        check(g.floorNumber==n && g.visitedCount()==1 && !g.liveBoss(),"floor entry");
        totals.starts=0;
        visit(g,totals,full);
        using Art::Theme;
        using Art::Event;
        constexpr Theme expected[]={Theme::Gate,Theme::Pool,Theme::Nerves,Theme::Ribs,Theme::Eye,
                                    Theme::Pool,Theme::Nerves,Theme::Ribs,Theme::Gate,Theme::Eye};
        constexpr Event events[]={Event::Tears,Event::Hand,Event::Walls,Event::Walls,Event::None,
                                  Event::Hand,Event::Walls,Event::Walls,Event::Tears,Event::Reflection};
        check(totals.scene.theme==expected[n-1],"floor theme");
        check(totals.starts<=1,"no duplicate events");
        if (full && (totals.starts!=int(n!=5) || totals.scene.event!=events[n-1]))
            std::cerr << "floor=" << n << " starts=" << totals.starts << " event=" << int(totals.scene.event) << '\n';
        if (full) check(totals.starts==int(n!=5) && totals.scene.event==events[n-1],"event count per floor");
        if (full) check(g.visitedCount()==g.roomCount(),"full exploration");
        if (n<10) descend(g,full);
    }
    check(g.screen==Screen::Victory && totals.bosses==2 && totals.ordinary==(full ? 37 : 28) &&
          totals.elites==(full ? 3 : 0) && totals.rooms==(full ? 80 : 48),"route totals");
    g.experience.pending=1;
    g.openLevelUp();
    auto elapsed=totals.scene.eventTime;
    totals.observe(g);
    check(totals.scene.eventTime==elapsed,"reflection suspended during upgrade");
    g.choose(0);
    totals.observe(g);
    check(totals.starts==1 && totals.scene.eventTime>elapsed,"reflection resumes without replay");
    g.start();
    totals.observe(g);
    check(!totals.scene.hall && totals.scene.open==1 && totals.scene.event!=Art::Event::Reflection &&
          totals.scene.eventTime<.05f && totals.scene.hurt==0,"visual reset on restart");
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
        for (int floor : {4,6,8}) for (int i=0;i<2;++i) eliteRoom(floor,i);
        Room g(7);
        g.testBoss(10);
        Totals death;
        death.observe(g);
        for (int i=0;i<16;++i) tick(g,false,{},.05f);
        g.player.takeHit(999);
        g.combat.enemies.at(0)->takeDamage(999);
        tick(g);
        death.observe(g);
        check(death.scene.event==Art::Event::None,"death never plays reflection");
        check(g.screen==Screen::Defeat && !g.currentRoom().cleared && !g.liveBoss(),"death before victory");
        g.start();
        death.observe(g);
        check(death.scene.floor==1 && !death.scene.hall && death.scene.hurt==0,"retry resets scene");
        g.returnToTitle();
        death.scene.update(g,Screen::Battle,100,{},.025f);
        check(!death.scene.hall && death.scene.floor==0 && death.scene.event==Art::Event::None,"title clears scene");
        g.start();
        check(g.floorNumber==1 && !g.locked() && g.player.health()==100 && g.kills==0,"retry after death");
#endif
        std::cout << "run checks=" << checks << " main=48 full=80 fights=42 failures=0\n";
    } catch (const std::exception& e) {
        std::cerr << "After " << checks << " checks: " << e.what() << '\n';
        return 1;
    }
}
