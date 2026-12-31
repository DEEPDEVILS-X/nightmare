#include "Layout.h"
#include "Room.h"
#include "raymath.h"
#include <cmath>
#include <cstdio>

namespace {
using namespace Balance;
int passed = 0, failed = 0;
void check(bool ok, const char* message) {
    if (ok) ++passed;
    else {
        ++failed;
        std::fprintf(stderr, "FAIL %s\n", message);
    }
}

bool overlaps(Rectangle a, Rectangle b) {
    return a.x < b.x+b.width && b.x < a.x+a.width &&
           a.y < b.y+b.height && b.y < a.y+a.height;
}

void damageResults() {
    Chaser target(playerSpawn);
    check(target.takeDamage(-5).lostHp==0 && target.hp==90, "reject negative damage");
    auto hit=target.takeDamage(83);
    check(hit.lostHp==83 && !hit.killed && hit.attacker==playerId, "partial hit");
    auto lethal=target.takeDamage(1000);
    check(lethal.lostHp==7 && lethal.killed && target.hp==0, "overkill only counts remaining hp");
    auto repeat=target.takeDamage(1);
    check(!repeat.lostHp && !repeat.killed, "no second death");
    Player p;
    p.switchWeapon();
    Combat combat;
    p.attack(combat);
    check(combat.arrows.at(0).attacker==playerId,"player arrow source");
    auto fatal=p.takeHit(500,target.id);
    check(fatal.lostHp==100 && fatal.killed && fatal.attacker==target.id,"player actual damage");
    check(!p.takeHit().lostHp,"dead player ignores hits");
}

void eliteAttacks() {
    Player p;
    std::vector<Shot> shots;
    Elite dog({500,420},Elite::Type::Hound);
    dog.update(0,p,shots);
    check(dog.phase==Phase::Windup && dog.aim.x==1,"first lock");
    p.enterRoom({500,480},false);
    dog.update(windup,p,shots);
    check(dog.phase==Phase::Windup && dog.timer==.55f && dog.strikeAim.x==1 &&
          dog.aim.y==1 && p.health()==100,"separate second lock");
    dog.update(.54f,p,shots);
    check(p.health()==100,"no early second hit");
    dog.update(.01f,p,shots);
    check(p.health()==88 && dog.phase==Phase::Recover && shots.empty(),"second swing damage");

    for (bool last : {false,true}) {
        Player target;
        Elite e({500,420},last ? Elite::Type::Executioner : Elite::Type::Eye);
        shots.clear();
        if (last) {
            e.update(0,target,shots);
            check(e.phase==Phase::Windup,"sweep first");
            e.update(windup,target,shots);
            check(target.health()==85 && e.phase==Phase::Recover && e.timer==1 && shots.empty(),"sweep then pause");
            e.update(.99f,target,shots);
            check(e.phase==Phase::Recover && shots.empty(),"full pause");
            e.update(.01f,target,shots);
        }
        check(e.phase==Phase::Track,"track before fan");
        e.update(trackTime,target,shots);
        check(e.phase==Phase::Locked && shots.empty(),"no early volley");
        target.enterRoom({500,500},false);
        int n=last ? 5 : 3;
        std::vector<Vector2> warnings;
        for (int i=0;i<n;++i) warnings.push_back(e.shotDirection(i));
        e.update(lockTime,target,shots);
        check(int(shots.size())==n && e.phase==Phase::Recover,"volley size");
        for (int i=0;i<int(shots.size());++i) {
            check(shots[i].attacker==e.id,"elite shot source");
            Vector2 expected=Vector2Rotate({1,0},(i-n/2)*18*DEG2RAD);
            check(Vector2Distance(warnings.at(i),shots[i].direction)<.001f &&
                  Vector2Distance(expected,shots[i].direction)<.001f &&
                  shots[i].damage==(last ? 15 : 13),"locked warning equals projectile");
        }
        if (last) {
            check(e.timer==1,"pause after volley");
            e.update(1,target,shots);
            check(e.phase==Phase::Chase,"returns to melee");
            e.update(.05f,target,shots);
            target.enterRoom({500,470},false);
            e.update(.05f,target,shots);
            check(e.phase==Phase::Windup && shots.size()==5,"no simultaneous attacks");
        }
    }
}

void eliteBuffs() {
    Player p;
    p.upgrade(Upgrade::Seal);
    p.enterRoom(playerSpawn,true);
    p.takeHit();
    check(p.shieldReady() && p.health()==100,"entry immunity keeps shield");
    for (int i=0;i<16;++i) p.update(.05f,{},{},false);
    p.update(.01f,{},{},true);
    p.takeHit();
    check(p.shieldReady() && p.health()==100,"rolling keeps shield");
    for (int i=0;i<4;++i) p.update(.05f,{},{},false);
    p.takeHit(15);
    p.takeHit(15);
    check(!p.shieldReady() && p.isInvincible() && p.health()==100,"block starts hurt immunity");
    for (int i=0;i<11;++i) p.update(.05f,{},{},false);
    p.takeHit(15);
    check(p.health()==85,"second valid hit hurts");
    p.enterRoom(playerSpawn,false);
    check(!p.shieldReady(),"safe room no shield");
    p.enterRoom(playerSpawn,true);
    check(p.shieldReady(),"shield renewed");
    p.upgrade(Upgrade::Contract);
    p.onClear();
    check(!p.shieldReady() && p.health()==95,"clear heals and resets shield");
    p.enterRoom(playerSpawn,true);
    p.onClear();
    check(p.health()==100,"heal capped");
    p.upgrade(Upgrade::Sacrifice);
    check(p.health()==85 && p.attributes().maxHp==85 && p.attributes().melee().damage==45 &&
          p.attributes().ranged().damage==33,"sacrifice cap and damage");
    p.upgrade(Upgrade::HeavyBlade);
    check(p.attributes().melee().damage==73 && !p.upgrade(Upgrade::Sacrifice),"sacrifice once across swaps");

    Player roller;
    for (int i=0;i<4;++i) roller.upgrade(Upgrade::Roll);
    roller.upgrade(Upgrade::FrozenTime);
    for (int i=0;i<23;++i) roller.update(.01f,{},{900,420},i==0);
    check(roller.isInvincible() && std::abs(roller.position().x-698)<.001f,"extended roll still invincible");
    roller.update(.01f,{},{900,420},false);
    check(!roller.isInvincible() && std::abs(roller.position().x-704)<.001f &&
          std::abs(roller.cooldown()-(1.2f/1.8f-.24f))<.001f,"B06 + B08 duration, distance and cooldown");
}

void bossVolleys() {
    for (int health : {bossHealth,finalBossHealth}) {
        Player player;
        Boss boss(player.position(),bossSpawn,health);
        std::vector<Shot> shots;
        for (int round=0;round<5;++round) {
            check(boss.state==Boss::State::WarnDash,"dash before volley");
            boss.update(dashWarning,player,shots);
            for (int i=0;i<100 && boss.state==Boss::State::Dash;++i)
                boss.update(.05f,player,shots);
            check(boss.state==Boss::State::AfterDash,"dash completed");
            boss.update(bossRecovery,player,shots);
            check(boss.state==Boss::State::WarnBurst && boss.timer==burstWarning,"full warning");
            std::array<Vector2,burstCount> warned{};
            float offset=health==finalBossHealth && round%2==1 ? 22.5f : 0.f;
            for (int i=0;i<burstCount;++i) {
                warned[i]=boss.burstDirection(i);
                auto expected=Vector2Rotate({1,0},(offset+45*i)*DEG2RAD);
                check(Vector2Distance(warned[i],expected)<.0001f,"boss phase angle");
            }
            boss.update(burstWarning/2,player,shots);
            if (round==0) boss.takeDamage(health/2);
            if (round==1) boss.takeDamage(1);
            check(shots.empty(),"no early shots");
            boss.update(burstWarning/2,player,shots);
            check(shots.size()==burstCount && boss.state==Boss::State::AfterBurst,"eight shots");
            for (int i=0;i<burstCount;++i)
                check(Vector2Distance(warned[i],shots.at(i).direction)<.0001f &&
                      shots[i].attacker==boss.id && shots[i].damage==bossDamage &&
                      shots[i].speed==burstSpeed,"locked warning equals shot");
            shots.clear();
            boss.update(bossRecovery,player,shots);
        }
    }
}

void layoutTests() {
    constexpr auto field=Layout::arena;
    static_assert(room.width == 1120 && room.height == 840);
    static_assert(field.width == 800 && field.height == 600);
    static_assert(playerSpawn.x == 560 && playerSpawn.y == 420);
    constexpr auto map = Layout::minimap;
    static_assert(map.width == 211 && map.height == 211);
    for (float x : {field.x-Layout::trim,field.x+field.width}) {
        Rectangle wall{x,field.y,Layout::trim,field.height};
        for (auto panel : {map,Layout::hp,Layout::inventory,Layout::experience,Layout::status})
            check(!overlaps(panel,wall),"side walls clear of HUD");
    }
    Rectangle panels[]{map,Layout::hp,Layout::inventory,Layout::experience,Layout::status,Layout::bossBar};
    for (auto panel : panels) {
        check(!overlaps(panel,field) && !overlaps(panel,Layout::overlay) &&
              panel.x >= 0 && panel.y >= 0 && panel.x+panel.width <= width &&
              panel.y+panel.height <= height, "panel bounds");
    }
    for (int i=0;i<int(std::size(panels));++i) for (int j=0;j<i;++j)
        check(!overlaps(panels[i],panels[j]), "panel separation");

    Vector2 centers[]{{664,76},{1064,376},{664,676},{264,376}};
    for (int i=0;i<4;++i) {
        Rectangle slot=Layout::doorSlots[i];
        Vector2 p=centers[i];
        bool aligned = i%2==0 ? slot.x+slot.width/2==p.x : slot.y+slot.height/2==p.y;
        check(aligned && !overlaps(slot,field) && p.x>=slot.x && p.x<=slot.x+slot.width &&
              p.y>=slot.y && p.y<=slot.y+slot.height, "door midpoint");
        for (auto panel : panels) check(!overlaps(slot,panel), "door clearance");
    }
}

void floorTests() {
    Room game(42);
    game.start();
    check(game.screen==Screen::Battle && game.floorNumber==1 && game.roomCount()==6 &&
          game.combat.enemies.empty() && !game.locked(), "safe entrance");
    check(insideRoom(game.player.position(),radius) &&
          Vector2Distance(game.player.position(),playerSpawn)==0, "player spawn");
#ifndef NDEBUG
    for (int n : {5,10}) {
        game.testBoss(n);
        check(game.floorNumber==n && game.liveBoss() && game.locked() &&
              game.currentRoom().id==game.currentFloor().exitId,"debug boss");
        game.combat.enemies.at(0)->takeDamage(999);
        game.update(0,{},{},false,false,false);
        while (game.screen==Screen::LevelUp) game.choose(0);
        check(!game.liveBoss() && (n==5 ? game.hasStairs() && game.screen==Screen::Battle :
               !game.hasStairs() && game.screen==Screen::Victory),"debug boss result");
    }
#endif
}

void movementTests() {
    for (int x=-1;x<=1;++x) for (int y=-1;y<=1;++y) {
        if (!x && !y) continue;
        Vector2 dir{float(x),float(y)};
        Player player;
        for (int i=0;i<100;++i) player.update(.05f,dir,playerSpawn,i==25 || i==60);
        Vector2 p=player.position();
        check(insideRoom(p,radius) && p.x==560+x*542 && p.y==420+y*402,"walk and roll to edge");
        Chaser enemy(playerSpawn);
        std::vector<Shot> shots;
        for (int i=0;i<160;++i) enemy.update(.05f,player,shots);
        check(insideRoom(enemy.center,enemy.hitRadius),"chaser bounds");
    }
    for (int i=0;i<360;++i) {
        Vector2 direction=Vector2Rotate({1,0},i*DEG2RAD);
        Boss boss(Vector2Add(bossSpawn,Vector2Scale(direction,50)));
        Vector2 p=boss.destination;
        assert(insideRoom(p,bossRadius));
        float gap=std::min({p.x-room.x,room.x+room.width-p.x,p.y-room.y,room.y+room.height-p.y});
        check(insideRoom(p,bossRadius) && std::abs(gap-bossRadius)<0.001f,"dash ends at wall");
    }
}
}

int main() {
    damageResults();
    eliteAttacks();
    eliteBuffs();
    bossVolleys();
    layoutTests();
    floorTests();
    movementTests();
    std::printf("%d passed, %d failed\n",passed,failed);
    return failed ? 1 : 0;
}
