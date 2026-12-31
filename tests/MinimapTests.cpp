#include "Minimap.h"
#include "Room.h"
#include <cmath>
#include <cstdio>
#include <stdexcept>

namespace {
using namespace Minimap;
using Dungeon::Kind;
int checks=0;
void check(bool ok,const char* message) {
    if (!ok) throw std::runtime_error(message);
    assert(ok);
    ++checks;
}
bool near(float a,float b) { return std::abs(a-b)<.001f; }
bool same(Vector2 a,Vector2 b) { return near(a.x,b.x) && near(a.y,b.y); }

void movement() {
    Room game(1);
    game.start();
    const auto start=build(game);
    check(near(start.size*start.size,15*15*2.5f),"room area multiplied by 2.5");
    check(same(center,{110.5f,129.5f}) && same(start.cells[0].position,center),"panel center");
    check(start.cells.size()==6 && start.passages.size()==5,"first floor counts");
    check(!start.cells[4].icon && !start.cells[5].icon,"unseen rewards hidden");
    for (auto e : start.passages)
        check(!(e.from==4 && e.to==5),"no link between reward rooms");
    game.player.enterRoom({840,420},false);
    auto east=build(game);
    for (int i=0;i<6;++i)
        check(same(east.cells[i].position,{start.cells[i].position.x-7.5f,start.cells[i].position.y}),"quarter width");
    game.player.enterRoom({560,630},false);
    check(same(build(game).cells[0].position,{center.x,center.y-7.5f}),"quarter height");
    game.player.enterRoom(Balance::playerSpawn,false);
    for (auto dir : {Vector2{1,0},Vector2{0,1},Vector2{-1,0},Vector2{0,-1}}) {
        game.update(0,{}, {560+dir.x*50,420+dir.y*50},false,false,false);
        auto v=build(game);
        check(same(v.tip,{center.x+7*dir.x,center.y+7*dir.y}),"four aim directions");
        check(same({(v.tip.x+v.left.x+v.right.x)/3,(v.tip.y+v.left.y+v.right.y)/3},center),"centroid");
        check(same(v.cells[2].position,start.cells[2].position),"north fixed");
    }
    game.update(.05f,{-1,0},{900,420},false,false,false);
    auto west=build(game);
    check(west.cells[0].position.x>center.x && same(west.tip,{center.x+7,center.y}),"walk west aim east");
    game.pauseOrResume();
    game.update(.05f,{1,0},{0,0},false,false,false);
    auto paused=build(game);
    check(same(paused.tip,west.tip) && same(paused.cells[0].position,west.cells[0].position),"pause");
}

void route() {
    Room g(2);
    g.start();
    auto use=[&](bool down){g.update(0,{}, {560,420},false,false,false,true,down);};
    g.player.enterRoom({1102,420},false);
    auto before=build(g);
    use(true);
    auto inside=build(g);
    check(g.currentRoom().id==1 && inside.cells[1].visited,"entered battle");
    check(near(before.cells[0].position.x-inside.cells[0].position.x,78.f/1120*30),"east transition");
    int locks=0;
    for (auto edge : inside.passages) {
        check(edge.locked==(edge.from==1 || edge.to==1),"lock endpoints");
        if (edge.locked) ++locks;
    }
    check(locks==3,"all battle doors");
    for (auto& e:g.combat.enemies) e->takeDamage(999);
    use(false);
    auto cleared=build(g);
    check(cleared.cells[1].cleared,"cleared mark");
    for (auto edge : cleared.passages) check(!edge.locked,"unlock");
    g.player.enterRoom({560,18},false);
    before=build(g);
    use(true);
    inside=build(g);
    check(near(inside.cells[1].position.y-before.cells[1].position.y,78.f/840*30),"north transition");
    check(inside.cells[4].icon==Kind::Chest,"visited chest");
    g.player.enterRoom(Balance::playerSpawn,false);
    use(false);
    use(true);
    check(g.screen==Screen::Chest && !build(g).cells[4].claimed,"inspect without claiming");
    g.choose(0);
    check(build(g).cells[4].claimed,"chest marked empty");
    g.player.enterRoom({560,822},false);
    use(false);
    use(true);
    auto back=build(g);
    check(g.currentRoom().id==1 && back.cells[1].cleared && back.cells[4].visited &&
          back.cells[4].claimed && back.cells[4].icon==Kind::Chest && !back.cells[5].icon,"revisit");
    g.start();
    auto reset=build(g);
    check(reset.cells.size()==6 && !reset.cells[1].visited && !reset.cells[4].icon,"fresh map");
}

void bounds() {
    for (int n=1;n<=10;++n) for (int t=0;t<8;++t) {
        auto floor=Dungeon::generate(n,{t%4,t>=4});
        for (const auto& here : floor.rooms) {
            for (float u : {0.f,1.f}) for (float v : {0.f,1.f}) {
                auto view=project(floor,here.id,Balance::roomPoint(u,v),{1,0},false);
                for (auto cell : view.cells) {
                    auto p=cell.position;
                    check(std::abs(p.x-center.x)+view.size/2<=100.501f &&
                          std::abs(p.y-center.y)+view.size/2<=100.501f,"furthest cell clipped");
                }
                for (const auto& edge : view.passages) {
                    auto a=view.cells[edge.from].position, b=view.cells[edge.to].position;
                    check(std::abs(a.x-b.x)+std::abs(a.y-b.y)>=view.size+2.999f,"door gap");
                }
            }
        }
    }
    auto floor=Dungeon::generate(4);
    auto preview=[&](int id){return project(floor,id,Balance::playerSpawn,{1,0},false);};
    check(!preview(0).cells[4].icon && preview(1).cells[4].icon==Kind::Elite,"connected elite warning");
    for (int i : {5,6}) {
        auto& r=floor.rooms[i];
        r.visited=true;
        r.claimed=true;
        auto cell=preview(2).cells[i];
        check(cell.claimed && cell.icon==r.kind,"claimed shrine or chest");
    }
}
}

int main() {
    try {
        movement();
        route();
        bounds();
        std::printf("minimap checks=%d layouts=80 failures=0\n",checks);
    } catch (const std::exception& error) {
        std::fprintf(stderr,"After %d checks: %s\n",checks,error.what());
        return 1;
    }
}
