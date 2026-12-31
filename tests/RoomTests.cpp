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
    check(target.takeDamage(-5).lostHp==0 && target.hp==180, "reject negative damage");
    auto hit=target.takeDamage(173);
    check(hit.lostHp==173 && !hit.killed && hit.attacker==playerId, "partial hit");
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
    using Type=Elite::Type;
    std::vector<Shot> shots;
    auto volley=[&](Elite& e,Player& p,int count,float step,float speed,int damage,float delay,bool ring=false) {
        auto warning=e.warningShots();
        check(e.phase==Phase::Locked && e.timer==delay && int(warning.size())==count,"full independent warning");
        // Move after the lock. Neither the fan nor the follow-up should bend.
        p.enterRoom({500,600},false);
        std::size_t before=shots.size();
        e.update(delay-.01f,p,shots);
        check(shots.size()==before && e.phase==Phase::Locked,"no early volley");
        e.update(.01f,p,shots);
        check(shots.size()==before+count,"volley count");
        if (int(warning.size())!=count || shots.size()!=before+count) return;
        for (int i=0;i<count;++i) {
            auto& shot=shots[before+i];
            float angle=(ring ? i : i-(count-1)*.5f)*step;
            auto expected=Vector2Rotate({1,0},angle*DEG2RAD);
            check(Vector2Distance(expected,shot.direction)<.0001f &&
                  Vector2Distance(warning[i].direction,shot.direction)==0 &&
                  Vector2Distance(warning[i].center,shot.center)==0,"warning matches actual ray");
            check(shot.attacker==e.id && shot.damage==damage && shot.speed==speed &&
                  warning[i].damage==damage && warning[i].speed==speed,"shot stats and attribution");
        }
    };
    auto recover=[&](Elite& e,Player& p,float duration,Phase next) {
        auto count=shots.size();
        check(e.phase==Phase::Recover && e.timer==duration && e.warningShots().empty(),"recovery starts");
        e.update(duration-.01f,p,shots);
        check(e.phase==Phase::Recover,"full recovery");
        e.update(.01f,p,shots);
        check(e.phase==next && shots.size()==count,"next cycle");
    };
    Elite dog({500,420},Type::Hound);
    Elite eye({500,420},Type::Eye);
    Elite axe({500,420},Type::Executioner);
    check(dog.maxHp==760 && eye.maxHp==1080 && axe.maxHp==1520,"elite health denominators");
    for (int cycle=0;cycle<2;++cycle) {
        Player p;
        dog.update(0,p,shots);
        check(dog.phase==Phase::Windup && dog.timer==.44f && dog.aim.x==1,"first lock");
        p.enterRoom({500,480},false);
        dog.update(.44f,p,shots);
        check(dog.phase==Phase::Windup && dog.timer==.42f && dog.strikeAim.x==1 &&
              dog.aim.y==1 && p.health()==100,"separate second lock");
        dog.update(.41f,p,shots);
        check(p.health()==100,"no early second hit");
        dog.update(.01f,p,shots);
        check(p.health()==87 && dog.phase==Phase::Locked,"second swing damage");
        check(dog.warningShots().size()==5 && dog.warningShots()[2].direction.y==1,"fan aimed after second swing");
        auto warned=dog.warningShots();
        auto start=shots.size();
        p.enterRoom(playerSpawn,false);
        dog.update(.42f,p,shots);
        check(shots.size()==start+5,"close hound follow-up");
        for (std::size_t k=0;k<warned.size();++k)
            check(Vector2Distance(warned[k].direction,shots.at(start+k).direction)==0,"hound lock persists");
        recover(dog,p,.48f,Phase::Chase);

        eye.update(.39f,p,shots);
        check(eye.phase==Phase::Track && eye.warningShots().size()==7,"eye tracks");
        eye.update(.01f,p,shots);
        volley(eye,p,7,14,245,14,.42f);
        volley(eye,p,6,14,245,14,.42f);
        recover(eye,p,.55f,Phase::Track);

        Player target;
        axe.update(0,target,shots);
        check(axe.phase==Phase::Windup && axe.timer==.44f,"executioner sweep");
        axe.update(.44f,target,shots);
        check(target.health()==84 && axe.phase==Phase::AimPause && axe.timer==.32f,"pause before aiming");
        axe.update(.32f,target,shots);
        volley(axe,target,9,13,255,16,.48f);
        volley(axe,target,12,30,195,16,.48f,true);
        recover(axe,target,.52f,Phase::Chase);
    }

    Player far;
    far.enterRoom({1050,420},false);
    Elite kite({100,420},Type::Hound);
    kite.update(1.49f,far,shots);
    check(kite.phase==Phase::Chase,"hound pursues");
    kite.update(.01f,far,shots);
    check(std::abs(kite.center.x-367)<.001f,"hound chase speed and limit");
    volley(kite,far,5,16,235,13,.42f);
    far.enterRoom({1050,420},false);
    Elite distant({100,420},Type::Executioner);
    distant.update(.85f,far,shots);
    check(distant.phase==Phase::Windup && std::abs(distant.center.x-261.5f)<.001f,"executioner chase limit");
    distant.update(.44f,far,shots);
    distant.update(.32f,far,shots);
    volley(distant,far,9,13,255,16,.48f);
    volley(distant,far,12,30,195,16,.48f,true);

    Combat combat;
    Player victim;
    for (int i=0;i<2;++i) {
        combat.shots.push_back({{500,420},{1,0},16,255,axe.id});
        combat.update(.5f,victim);
        check(victim.health()==84 && combat.shots.empty(),"swept hit and invulnerable consumption");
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
    using State=Boss::State;
    for (bool final : {false,true}) {
        Player player;
        Boss boss(player.position(),{100,420},final ? Boss::Type::BlindLord : Boss::Type::Watcher);
        std::vector<Shot> shots;
        for (int cycle=0;cycle<4;++cycle) {
            bool hard=final && cycle>=2;
            check((boss.stage==Boss::Stage::Enraged)==hard,"phase locked at cycle start");
            check(boss.state==State::WarnDash && boss.timer==(final?.62f:.68f),"first dash warning");
            boss.update(boss.timer,player,shots);
            if (hard && cycle==2) player.enterRoom({560,200},false);
            if (hard && cycle==3) player=Player{};
            boss.update(2,player,shots);
            if (hard) {
                auto aim=Vector2Normalize(Vector2Subtract(player.position(),boss.center));
                check(boss.state==State::WarnDash && boss.timer==.55f &&
                      Vector2Distance(boss.aim,aim)<.0001f,"second dash relocks");
                if (cycle==3) {
                    check(player.health()==81,"first dash hits once");
                    for (int i=0;i<11;++i) player.update(.05f,{},{},false);
                }
                player.enterRoom(playerSpawn,false);
                boss.update(.55f,player,shots);
                check(boss.state==State::Dash && Vector2Distance(boss.aim,aim)<.0001f,"second aim locked");
                boss.update(2,player,shots);
                if (cycle==3) check(player.health()==62,"second dash hits independently");
            }
            check(boss.state==State::AfterDash && boss.timer==(final?.32f:.40f),"dash recovery");
            boss.update(boss.timer,player,shots);
            int count=hard?20:final?16:12;
            for (int r=0;r<(hard?3:2);++r) {
                float delay=r?.42f:final?.55f:.58f;
                float speed=hard?(r==1?185:215):final?210:190;
                float offset=r==1?180.f/count:0;
                check(boss.state==State::WarnBurst && boss.timer==delay,"independent ring warning");
                auto plan=boss.warningShots();
                check(plan.size()==count,"planned ring size");
                boss.update(delay/2,player,shots);
                if (!r && cycle==0) boss.takeDamage(final?1699:800);
                if (!r && cycle==1) boss.takeDamage(1);
                check(shots.empty() && (boss.stage==Boss::Stage::Enraged)==hard,"no early release or phase change");
                boss.update(delay/2,player,shots);
                check(shots.size()==count,"released ring size");
                for (int i=0;i<count;++i) {
                    auto expected=Vector2Rotate({1,0},(offset+360.f*i/count)*DEG2RAD);
                    const auto& shot=shots.at(i);
                    check(Vector2Distance(plan.at(i).direction,expected)<.0001f &&
                          Vector2Distance(plan[i].direction,shot.direction)==0 &&
                          shot.attacker==boss.id && shot.damage==(final?19:16) &&
                          shot.speed==speed && Vector2Distance(shot.center,boss.center)==0,"locked ring");
                }
                check(Vector2Distance(shots[0].direction,shots[1].direction)*200>50,"ring gap");
                shots.clear();
            }
            check(boss.state==State::AfterBurst && boss.timer==(final&&!hard?.52f:.65f) &&
                  boss.warningShots().empty(),"end of volley");
            boss.update(boss.timer,player,shots);
        }
    }

    Player player;
    Boss boss(player.position(),{100,420});
    std::vector<Shot> shots;
    boss.update(.68f,player,shots);
    boss.update(.6f,player,shots);
    check(player.health()==84 && std::abs(boss.center.x-604)<.001f,"swept dash at low fps");
    player.enterRoom({800,420},false);
    for (int i=0;i<12;++i) player.update(.05f,{},{},false);
    check(!player.isInvincible(),"second contact unprotected");
    boss.update(.6f,player,shots);
    check(player.health()==84,"one hit per dash");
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
        int layers=n==5?1:2;
        game.testBoss(n,1);
        const auto& stats=game.player.attributes();
        check(game.player.activeId()==WeaponId::TwinBlades && stats.layers(Upgrade::Haste)==layers &&
              stats.layers(Upgrade::Bell)==layers && stats.layers(Upgrade::Leech)==layers,"leech build");
        game.testBoss(n,2);
        check(game.player.activeId()==WeaponId::Ricochet && stats.layers(Upgrade::Spread)==layers &&
              stats.layers(Upgrade::BloodBurst)==layers && game.player.current(true).level==layers,"bounce build");
        game.testBoss(n,3);
        check(game.player.activeId()==WeaponId::PoisonBow && game.player.current(false).type==WeaponId::HolySword &&
              stats.layers(Upgrade::Soul)==layers && stats.layers(Upgrade::Mirror)==layers &&
              stats.layers(Upgrade::Corrosion)==layers,"poison build");
        game.testBoss(n);
        check(!stats.layers(Upgrade::Mirror) && game.player.collection(true).size()==1 &&
              game.player.collection(false).size()==1,"bare boss shortcut resets build");
        check(!game.liveBoss() && game.locked(),"guards before boss");
        for (auto& e:game.combat.enemies) e->takeDamage(999);
        game.update(0,{},{},false,false,false);
        for (int i=0;i<18;++i) game.update(.05f,{},{},false,false,false);
        check(game.floorNumber==n && game.liveBoss() && game.locked() &&
              game.currentRoom().id==game.currentFloor().exitId,"debug boss");
        game.combat.enemies.at(0)->takeDamage(game.combat.enemies.at(0)->hp);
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
