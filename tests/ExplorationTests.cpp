#include "Room.h"
#include "raymath.h"
#include <iostream>
#include <stdexcept>

namespace {
int checks = 0;
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
    ++checks;
}

void tick(Room& game, bool use = false, Vector2 move = {}, float dt = 0) {
    game.update(dt, move, {}, false, false, false, true, use);
}

void place(Room& game, float x, float y) {
    game.player.enterRoom({x,y}, false);
    tick(game);
}

void cross(Room& game, float x, float y, int id, Vector2 expected) {
    place(game,x,y);
    check(game.nearbyDoor()!=Dungeon::noRoom, "expected open door");
    tick(game,true);
    check(game.currentRoom().id==id && game.currentRoom().visited, "destination");
    check(Vector2Distance(game.player.position(),expected)<0.001f, "opposite landing");
    check(game.screen==Screen::Battle, "unexpected settlement");
}

void clear(Room& game) {
    for (auto& enemy : game.combat.enemies) enemy->takeDamage(999);
    game.combat.shots.push_back({{500,300},{1,0}});
    tick(game);
    check(game.screen==Screen::Battle && game.currentRoom().cleared && !game.locked(), "clear once");
    check(game.combat.shots.empty() && game.combat.enemies.empty(), "clear hostile shots");
}

void route() {
    Room g(42);
    g.start();
    for (int i=0;i<60;++i) tick(g,false,{},.05f);
    check(g.currentRoom().id==0 && g.roomCount()==6 && g.visitedCount()==1 &&
          g.kills==0 && !g.locked() && g.screen==Screen::Battle, "safe entrance");
    place(g,1071,420);
    tick(g,true);
    check(g.currentRoom().id==0, "49 pixels from wall");
    place(g,1072,463);
    tick(g,true);
    check(g.currentRoom().id==0, "43 pixels from midpoint");
    cross(g,1072,462,1,{60,420});
    check(g.locked() && g.combat.enemies.size()==3 && g.player.isInvincible(), "first battle");
    check(g.combat.enemies.front()->center.x>560, "far spawn");
    place(g,18,420);
    tick(g,true);
    check(g.currentRoom().id==1 && g.nearbyDoor()==Dungeon::noRoom, "locked return");
    clear(g);
    check(g.kills==3,"first room");
    for (int i=0;i<15;++i) tick(g,false,{},.05f);
    check(!g.player.isInvincible(),"protection expired");
    cross(g,560,18,4,{560,780});
    check(!g.player.isInvincible() && !g.locked(), "no safe entry protection");
    // Hold E from arrival, then walk back into the south interaction zone.
    for (int i=0;i<10;++i) tick(g,true,{0,1},.05f);
    check(g.currentRoom().id==4 && g.nearbyDoor()==2, "held key must not return");
    place(g,1102,420);
    tick(g,true);
    check(g.currentRoom().id==4 && g.nearbyDoor()==Dungeon::noRoom, "no chest to shrine door");
    place(g,613,420);
    check(!g.nearObject(),"outside inspection radius");
    place(g,612,420);
    tick(g,true);
    check(g.screen==Screen::Chest, "chest opened");
    g.pauseOrResume();
    cross(g,560,822,1,{560,60});
    check(g.currentRoom().cleared && g.combat.enemies.empty(), "safe revisit");
    cross(g,18,420,0,{1060,420});
    cross(g,1102,420,1,{60,420});
    check(g.kills==3 && g.experience.xp==30 && g.visitedCount()==3 &&
          !g.player.isInvincible(), "no duplicate kills or XP");
    cross(g,1102,420,2,{60,420});
    check(g.combat.enemies.size()==4 && g.locked(), "second battle");
    g.combat.enemies.front()->takeDamage(999);
    tick(g);
    check(g.screen==Screen::LevelUp,"mid wave upgrade");
    g.choose(0);
    check(g.locked() && g.kills==4 && g.combat.enemies.back()->ranged, "still locked");
    clear(g);
    cross(g,560,18,5,{560,780});
    place(g,18,420);
    tick(g,true);
    check(g.currentRoom().id==5, "no shrine to chest door");
    place(g,560,420);
    tick(g,true);
    check(g.screen==Screen::Reward && g.offers().size()==3, "shrine choices");
    g.pauseOrResume();
    cross(g,560,822,2,{560,60});
    cross(g,560,822,3,{560,60});
    place(g,560,420);
    tick(g,true);
    check(g.currentRoom().kind==Dungeon::Kind::Stairs && g.kills==7 &&
          g.visitedCount()==6 && g.screen==Screen::Battle && g.floorNumber==1, "stairs only");
    cross(g,560,18,2,{560,780});
    check(g.kills==7 && g.combat.enemies.empty() && !g.locked(), "back from stairs");
}

void transition() {
    Room g(7);
    g.start();
    g.player.takeHit();
    g.player.upgrade(Upgrade::Damage);
    place(g,1102,420);
    g.update(0,{}, {560,420},false,true,true);
    g.update(.01f,{1,0},{560,420},true,false,false);
    check(g.player.rolling() && !g.combat.arrows.empty(), "rolling with arrow in flight");
    float cooldown=g.player.cooldown();
    g.combat.pending.push_back({WeaponId::TwinBlades,{500,300},{1,0},.12f,82,85,12,{}});
    g.combat.slashLeft=.1f;
    g.combat.slashContacts.push_back({500,300});
    g.combat.shots.push_back({{500,300},{1,0}});
    g.pauseOrResume();
    tick(g,true);
    check(g.currentRoom().id==0 && g.player.cooldown()==cooldown,"pause");
    g.pauseOrResume();
    tick(g,true);
    check(g.currentRoom().id==0,"held through pause");
    tick(g);
    tick(g,true);
    check(g.currentRoom().id==1 && !g.player.rolling() && g.player.cooldown()==cooldown, "stop roll only");
    check(g.player.usingBow() && g.player.health()==90 && g.player.attributes().ranged().damage==22, "keep stats");
    g.player.attack(g.combat);
    check(g.combat.arrows.empty() && g.combat.shots.empty() && g.combat.slashLeft==0 &&
          g.combat.slashContacts.empty() && g.combat.pending.empty(), "weapon cooldown and transient cleanup");
    for (int i=0;i<14;++i) tick(g,false,{},.05f);
    check(g.player.isInvincible(),"protected for 0.70 seconds");
    tick(g,false,{},.05f);
    g.player.upgrade(Upgrade::Contract);
    g.experience.gain(30);
    g.player.takeHit(999);
    g.combat.enemies.front()->takeDamage(999);
    tick(g);
    check(g.screen==Screen::Defeat && !g.currentRoom().cleared, "death priority");
    check(g.player.health()==0 && g.kills==1 && g.experience.level==2 &&
          g.experience.pending==1, "count death once without healing or opening level panel");
    g.returnToTitle();
    g.start();
    check(g.exploring() && g.kills==0 && g.combat.enemies.empty(), "safe Enter");
}
}

int main() {
    try {
        route();
        transition();
        std::cout << "exploration checks=" << checks << " failures=0\n";
    } catch (const std::exception& error) {
        std::cerr << "After " << checks << " checks: " << error.what() << '\n';
        return 1;
    }
}
