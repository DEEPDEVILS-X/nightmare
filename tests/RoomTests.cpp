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

void layoutTests() {
    constexpr auto field=Layout::arena;
    static_assert(room.width == 1120 && room.height == 840);
    static_assert(field.width == 800 && field.height == 600);
    static_assert(playerSpawn.x == 560 && playerSpawn.y == 420);
    constexpr auto map = Layout::minimap;
    static_assert(map.width == 211 && map.height == 211);
    for (float x : {field.x-Layout::trim,field.x+field.width}) {
        Rectangle wall{x,field.y,Layout::trim,field.height};
        for (auto panel : {map,Layout::hp,Layout::inventory,Layout::status})
            check(!overlaps(panel,wall),"side walls clear of HUD");
    }
    Rectangle panels[]{map,Layout::hp,Layout::inventory,Layout::status,Layout::bossBar};
    for (auto panel : panels) {
        check(!overlaps(panel,field) && !overlaps(panel,Layout::overlay) &&
              panel.x >= 0 && panel.y >= 0 && panel.x+panel.width <= width &&
              panel.y+panel.height <= height, "panel bounds");
    }
    for (int i=0;i<5;++i) for (int j=0;j<i;++j)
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
    for (int n=1;n<=Room::floorCount;++n) {
        const auto& enemies=game.combat.enemies;
        check(game.floorNumber==n && game.screen==Screen::Battle &&
              enemies.size()==(n==5 ? 1u : unsigned(n)), "five original encounters");
        check(insideRoom(game.player.position(),radius) &&
              Vector2Distance(game.player.position(),playerSpawn)==0, "player spawn");
        for (const auto& e : enemies) {
            check(insideRoom(e->center,e->hitRadius) &&
                  Vector2Distance(e->center,playerSpawn)>radius+e->hitRadius, "enemy spawn");
            for (const auto& other : enemies) if (other!=e)
                check(Vector2Distance(e->center,other->center)>e->hitRadius+other->hitRadius,
                      "distinct spawns");
            e->takeDamage(999);
        }
        game.update(.01f,{},{},false,false,false);
        if (n<Room::floorCount) {
            check(game.screen==Screen::Reward,"reward before gate");
            game.choose(0);
            game.nextFloor();
        }
    }
    check(game.screen==Screen::Victory && game.kills==11,"victory");
#ifndef NDEBUG
    game.testBoss();
    check(game.floorNumber==5 && game.combat.enemies.size()==1 &&
          dynamic_cast<Boss*>(game.combat.enemies.front().get()),"F5");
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
    layoutTests();
    floorTests();
    movementTests();
    std::printf("%d passed, %d failed\n",passed,failed);
    return failed ? 1 : 0;
}
