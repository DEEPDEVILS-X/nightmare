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
    int xp=0;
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
    check(!g.liveBoss(),"no boss before guards");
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
        check(count>=3 && count<=6,"opening wave");
    } else if (r.kind==Kind::Elite) {
        ++totals.elites;
        check((n==4 || n==6 || n==8) && count==(n==8 ? 3 : 2),"elite guards");
    } else if (r.kind==Kind::Boss) {
        ++totals.bosses;
        check((n==5 || n==10) && count==(n==5 ? 2 : 3) && !g.hasStairs(),"boss guards");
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
        constexpr int expectedCounts[10][6]={
            {3,4},{4,5},{4,5,6},{5,6},{5,6,7,6},{6,7,8},
            {7,8,7,8,9},{8,9,8,10},{8,9,10,9,10,11},{9,10,11,10,11,12}};
        int index=0;
        for (int k=0;k<r.id;++k) if (g.currentFloor().rooms[k].kind==Kind::Battle) ++index;
        bool ordinary=r.kind==Kind::Battle;
        int total=ordinary ? expectedCounts[n-1][index] : count+1;
        int first=ordinary && total>=7 ? (total+1)/2 : count;
        check(count==first,"first wave size");
        int killed=0;
        while (killed<total) {
            bool leader=!ordinary && killed>0;
            int size=int(g.combat.enemies.size());
            check(size>0 && size==(killed ? total-first : first),"spawn exact count");
            if (r.kind!=Kind::Boss || killed)
                for (auto& e:g.combat.enemies)
                    check(Vector2Distance(e->center,g.player.position())>=260,"player clearance");
            int ranged=0;
            for (auto& e:g.combat.enemies) {
                check(Balance::insideRoom(e->center,e->hitRadius),"inside");
                for (auto& other:g.combat.enemies) if (other!=e)
                    check(Vector2Distance(e->center,other->center)>=110,"spacing");
                if (leader) {
                    if (r.kind==Kind::Boss) check(g.liveBoss() && e->hp==(n==5 ? 1600 : 3400) && e->maxHp==e->hp,"boss hp");
                    else check(e->elite,"elite after guards");
                } else {
                    check(e->hp==(e->ranged ? 116+12*(n-1) : 144+16*(n-1)),"floor hp");
                    if (e->ranged) {
                        check(std::abs(e->timer-(.70f-.02f*(n-1)+.22f*ranged))<.0001f,"stagger");
                        ++ranged;
                    }
                }
                e->takeDamage(e->hp);
            }
            if (!leader) {
                bool last=ordinary && (index==5 || !expectedCounts[n-1][index+1]);
                int expected=ordinary ? (n==1 && !index ? 0 : (size+1)/3) : 1;
                if (killed && n>=7 && last) ++expected;
                check(ranged==expected,"shooter composition");
            }
            killed+=size;
            int xp=leader ? (r.kind==Kind::Elite ? 30 : 100) : size*10;
            Experience expected=g.experience;
            expected.gain(xp);
            totals.xp+=xp;
            totals.kills+=size;
            g.combat.shots.push_back({{500,300},{1,0}});
            tick(g);
            totals.observe(g);
            check(g.experience.level==expected.level && g.experience.xp==expected.xp &&
                  g.experience.pending==expected.pending && g.kills==totals.kills,"single settlement");
            while (g.screen==Screen::LevelUp) {
                check(g.experience.pending>0 && g.offers().size()==3,"level options");
                g.choose(0);
            }
            totals.observe(g);
            if (killed<total) {
                check(g.locked() && !r.cleared && !g.nearObject() && !g.hasStairs() &&
                      g.combat.shots.empty() && r.chestOffers.empty() && r.shrineOffers.empty(),"no early rewards");
                auto delay=g.warningTime();
                check(delay==(ordinary ? .75f : .9f) && int(g.spawnWarnings().size())==total-killed,"warnings");
                if (ordinary && n==10) {
                    auto point=g.spawnWarnings().front();
                    g.player.enterRoom(point,false);
                    tick(g,false,{},.05f);
                    check(g.warningTime()==delay && g.locked(),"unsafe wave restarts warning");
                    for (auto p:g.spawnWarnings()) check(Vector2Distance(point,p)>=260,"unsafe point replaced");
                }
                g.pauseOrResume();
                tick(g,false,{},.05f);
                g.pauseOrResume();
                check(g.warningTime()==delay,"paused wave");
                for (int frame=0;frame<(ordinary ? 15 : 18);++frame) {
                    check(g.locked() && g.combat.enemies.empty() && g.nearbyDoor()<0,"lock in gap");
                    tick(g,false,{},.05f);
                }
                check(g.spawnWarnings().empty() && g.kills==totals.kills,"no duplicate kills");
            }
        }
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
    int guards=floor==8 ? 3 : 2;
    check(r.kind==Kind::Elite && g.locked() && int(g.combat.enemies.size())==guards,"debug guards");
    for (auto& e:g.combat.enemies) e->takeDamage(999);
    tick(g);
    check(g.locked() && !r.cleared && !g.nearObject(),"no guard reward");
    for (int i=0;i<18;++i) tick(g,false,{},.05f);
    check(g.combat.enemies.size()==1,"debug elite spawn");
    check(!g.nearObject() && r.chestOffers.empty() && r.shrineOffers.empty(),"no early reward");
    auto& enemy=*g.combat.enemies.front();
    check(enemy.elite && enemy.hp==enemy.maxHp && enemy.hp==(floor==4 ? 760 : floor==6 ? 1080 : 1520),"elite hp");
    for (int i=0;i<16;++i) tick(g,false,{},.05f);
    g.player.takeHit(25);
    enemy.takeDamage(enemy.hp);
    tick(g);
    check(g.screen==Screen::LevelUp,"elite level");
    g.pauseOrResume();
    check(g.kills==guards+1 && g.experience.xp==guards*10-10 && !g.locked() && r.cleared && !r.claimed,"elite XP");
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
    for (int i=0;i<25 && g.locked();++i) {
        for (auto& e:g.combat.enemies) e->takeDamage(999);
        tick(g,false,{},.05f);
        while (g.screen==Screen::LevelUp) g.choose(g.offers()[0]==U::Health ? 1 : 0);
    }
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

void waveState() {
    Room g(93);
    g.start();
    // Exercise a two-wave battle using the seventh-floor table in the first map.
    g.floorNumber=7;
    g.player.upgrade(Upgrade::Seal);
    g.player.upgrade(Upgrade::Contract);
    g.player.upgrade(Upgrade::Frenzy);
    go(g,1);
    check(g.player.shields()==1 && g.combat.enemies.size()==4,"fresh battle");
    for (int i=0;i<15;++i) tick(g,false,{},.05f);
    g.player.takeHit(10);
    for (int i=0;i<11;++i) tick(g,false,{},.05f);
    g.player.takeHit(20);
    for (auto& e:g.combat.enemies) e->takeDamage(999);
    tick(g);
    check(g.screen==Screen::LevelUp && g.locked() && g.player.health()==80 &&
          g.player.attributes().frenzyRooms==2,"no settlement between waves");
    g.pauseOrResume();
    auto pos=g.player.position();
    tick(g,false,{1,0},.05f);
    check(g.player.position().x>pos.x,"free movement between waves");
    auto left=g.warningTime();
    g.openLevelUp();
    tick(g,false,{},.05f);
    check(g.screen==Screen::LevelUp && g.warningTime()==left,"deferred level freezes timer");
    g.pauseOrResume();
    for (int i=0;i<14;++i) tick(g,false,{},.05f);
    check(g.combat.enemies.size()==3 && !g.player.isInvincible() && !g.player.shields(),"no wave entry bonuses");
    for (auto& e:g.combat.enemies) e->takeDamage(999);
    tick(g);
    tick(g);
    check(!g.locked() && g.player.health()==90 && g.player.attributes().frenzyRooms==1 &&
          g.kills==7,"exactly one room settlement");
}

void enemyGrowth() {
    Player p;
    Combat c;
    Shooter shooter({200,200},Balance::floorStats(10,true),2);
    shooter.update(.95f,p,c.shots);
    check(shooter.phase==Phase::Track,"third shooter delayed");
    shooter.update(.01f,p,c.shots);
    check(shooter.phase==Phase::Locked && c.shots.empty(),"third shooter locked");
    shooter.update(.45f,p,c.shots);
    check(c.shots.size()==1 && c.shots[0].speed==254 && c.shots[0].damage==17,"floor ten projectile");
    Chaser melee({500,420},Balance::floorStats(10,false));
    melee.update(0,p,c.shots);
    melee.update(.41f,p,c.shots);
    check(p.health()==83 && melee.phase==Phase::Recover,"floor ten melee");
    c.shots.clear();
    for (int i=0;i<2;++i) c.enemies.push_back(std::make_unique<Chaser>(Vector2{200,200},Balance::floorStats(10,false)));
    c.update(.05f,p,true);
    float gap=Vector2Distance(c.enemies[0]->center,c.enemies[1]->center);
    check(gap>0 && gap<10,"soft separation from coincident centers");
}

void run(bool full,int variant) {
    Room g(123);
    g.testLayout={variant%4,variant>=4};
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
    check(g.kills==(full ? 298 : 205) && totals.xp==(full ? 3220 : 2230) &&
          g.experience.level==(full ? 23 : 18) && g.experience.xp==(full ? 30 : 190),"route budget");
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
        enemyGrowth();
        waveState();
        for (int v=0;v<8;++v) { run(false,v); run(true,v); }
#ifndef NDEBUG
        for (int floor : {4,6,8}) for (int i=0;i<2;++i) eliteRoom(floor,i);
        Room g(7);
        g.testBoss(10);
        for (auto& e:g.combat.enemies) e->takeDamage(999);
        tick(g);
        for (int i=0;i<18;++i) tick(g,false,{},.05f);
        Totals death;
        death.observe(g);
        for (int i=0;i<16;++i) tick(g,false,{},.05f);
        g.player.takeHit(999);
        g.combat.enemies.at(0)->takeDamage(g.combat.enemies.at(0)->hp);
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
        std::cout << "run checks=" << checks << " layouts=80 main=205/2230 full=298/3220 failures=0\n";
    } catch (const std::exception& e) {
        std::cerr << "After " << checks << " checks: " << e.what() << '\n';
        return 1;
    }
}
