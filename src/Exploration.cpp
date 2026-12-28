#include "Room.h"
#include "raymath.h"
#include <cmath>

namespace {
using namespace Balance;
// Same order as Dungeon::Direction. A step east puts us west of the new center.
constexpr Vector2 outward[] = {{0,-1}, {1,0}, {0,1}, {-1,0}};
constexpr float wallDistance(int direction) {
    return (direction % 2 == 0 ? room.height : room.width) / 2;
}
}

void Room::start() {
    beginRun(1);
}

#ifndef NDEBUG
void Room::testElite(int number) {
    assert(number==4 || number==6 || number==8);
    beginRun(number);
    for (const auto& r : map.rooms) {
        if (r.kind==Dungeon::Kind::Elite) {
            enterRoom(r.id,playerSpawn);
            return;
        }
    }
    assert(false);
}

void Room::testBoss(int number) {
    assert(number==5 || number==floorCount);
    beginRun(number);
}
#endif

void Room::beginRun(int number) {
    player = Player{};
    experience = {};
    afterLevel = Screen::Battle;
    kills = 0;
    useHeld = false;
    runSeed = rng();
    loadFloor(number, number==5 || number==floorCount);
}

void Room::loadFloor(int number, bool atBoss) {
    gateTime = 0;
    floorNumber = number;
#if defined(NDEBUG) && !defined(FIXED_LAYOUT)
    map = Dungeon::generateSeeded(number,runSeed);
#else
    map = Dungeon::generate(number);
#endif
    enterRoom(atBoss ? map.exitId : 0,playerSpawn);
    screen = Screen::Battle;
}

void Room::returnToTitle() {
    map = {};
    combat = Combat{};
    encounterActive = confirmStairs = false;
    screen = Screen::Title;
}

void Room::pauseOrResume() {
    if (screen==Screen::Reward || screen==Screen::Chest) screen = Screen::Battle;
    else if (screen==Screen::LevelUp) screen = afterLevel;
    else if (confirmStairs) {
        confirmStairs = false;
        gateTime = 0;
    }
    else if (screen==Screen::Battle) screen = Screen::Paused;
    else if (screen==Screen::Paused) screen = Screen::Battle;
}

bool Room::hasStairs() const {
    if (!exploring() || floorNumber==floorCount) return false;
    const auto& r = currentRoom();
    return r.kind==Dungeon::Kind::Stairs || (r.kind==Dungeon::Kind::Boss && r.cleared);
}

bool Room::pendingElite() const {
    for (const auto& r : map.rooms)
        if (r.kind==Dungeon::Kind::Elite && !r.cleared) return true;
    return false;
}

const Boss* Room::liveBoss() const {
    if (!encounterActive || currentRoom().kind!=Dungeon::Kind::Boss) return nullptr;
    for (const auto& e : combat.enemies)
        if (e->hp>0) return dynamic_cast<const Boss*>(e.get());
    return nullptr;
}

int Room::visitedCount() const {
    return static_cast<int>(std::count_if(map.rooms.begin(), map.rooms.end(),
        [](const Dungeon::Room& r) { return r.visited; }));
}

int Room::nearbyDoor() const {
    if (!exploring() || encounterActive) return Dungeon::noRoom;
    Vector2 offset = Vector2Subtract(player.position(), playerSpawn);
    for (int i = 0; i < 4; ++i) {
        if (currentRoom().neighbors[i] == Dungeon::noRoom) continue;
        Vector2 normal = outward[i];
        float depth = wallDistance(i) - Vector2DotProduct(offset, normal);
        float side = Vector2DotProduct(offset, {-normal.y, normal.x});
        if (depth <= doorReach && std::abs(side) <= doorHalfWidth) return i;
    }
    return Dungeon::noRoom;
}

bool Room::nearObject() const {
    if (!exploring()) return false;
    auto kind = currentRoom().objectKind();
    return (kind == Dungeon::Kind::Chest || kind == Dungeon::Kind::Shrine || hasStairs()) &&
           Vector2Distance(player.position(), playerSpawn) <= objectReach;
}

bool Room::interact() {
    int door = nearbyDoor();
    if (door != Dungeon::noRoom) {
        int target = currentRoom().neighbors[door];
        Vector2 offset = Vector2Scale(outward[door], wallDistance(door) - entryInset);
        enterRoom(target, Vector2Subtract(playerSpawn, offset));
        return true; // Do not send this frame's input to the destination.
    }
    if (nearObject() && hasStairs()) {
        bool unclaimed = std::any_of(map.rooms.begin(),map.rooms.end(),[](const Dungeon::Room& r) {
            return (r.objectKind()==Dungeon::Kind::Chest || r.objectKind()==Dungeon::Kind::Shrine) && !r.claimed;
        });
        if (!confirmStairs && (unclaimed || pendingElite())) confirmStairs = true;
        else {
            confirmStairs = false;
            screen = Screen::Descending;
        }
        return true;
    }
    if (nearObject() && currentRoom().objectKind()==Dungeon::Kind::Shrine) {
        openShrine();
        return true;
    }
    if (nearObject() && currentRoom().objectKind()==Dungeon::Kind::Chest) {
        openChest();
        return true;
    }
    return false;
}

void Room::enterRoom(int id, Vector2 spawn) {
    roomId = id;
    auto& destination = map.rooms.at(id);
    destination.visited = true;
    confirmStairs = false;
    combat = Combat{};
    using Dungeon::Kind;
    auto kind = destination.kind;
    encounterActive = !destination.cleared &&
        (kind==Kind::Battle || kind==Kind::Boss || kind==Kind::Elite);
    assert(insideRoom(spawn, radius));
    player.enterRoom(spawn, encounterActive);
    if (!encounterActive) return;

    auto points = spawnPoints;
    std::stable_sort(points.begin(), points.end(), [spawn](Vector2 a, Vector2 b) {
        return Vector2DistanceSqr(a, spawn) > Vector2DistanceSqr(b, spawn);
    });
    if (kind==Kind::Boss) {
        int health = floorNumber==floorCount ? finalBossHealth : bossHealth;
        combat.enemies.push_back(std::make_unique<Boss>(spawn,points[0],health));
    } else if (kind==Kind::Elite) {
        assert(floorNumber==4 || floorNumber==6 || floorNumber==8);
        auto type=floorNumber==4 ? Elite::Type::Hound :
                  floorNumber==6 ? Elite::Type::Eye : Elite::Type::Executioner;
        combat.enemies.push_back(std::make_unique<Elite>(points[0],type));
    } else {
        int index=0;
        for (int i=0;i<id;++i)
            if (map.rooms[i].kind==Kind::Battle) ++index;
        assert(index<6);
        Encounter group=battles[floorNumber-1][index];
        int count = group.chasers + group.shooters;
        assert(count>0 && count<=int(points.size()) && group.shooters<=2);
        for (int i=0; i<group.chasers; ++i)
            combat.enemies.push_back(std::make_unique<Chaser>(points[i]));
        for (int i=group.chasers; i<count; ++i)
            combat.enemies.push_back(std::make_unique<Shooter>(points[i]));
    }
    for (const auto& enemy : combat.enemies)
        assert(insideRoom(enemy->center, enemy->hitRadius));
    combat.update(0, player);
}

void Room::finishEncounter() {
    auto& cleared = map.rooms[roomId];
    cleared.cleared = true;
    player.onClear();
    if (cleared.kind==Dungeon::Kind::Elite) {
        if (floorNumber==4) cleared.chestOffers={Upgrade::HeavyBlade,Upgrade::Contract};
        if (floorNumber==6) cleared.shrineOffers={Upgrade::FrozenTime,Upgrade::Seal};
        if (floorNumber==8) cleared.chestOffers={Upgrade::ThousandEyes,Upgrade::Sacrifice};
    }
    encounterActive = false;
    combat.shots.clear();
    combat.arrows.clear();
    if (floorNumber==floorCount && cleared.kind==Dungeon::Kind::Boss) {
        screen = Screen::Victory;
        combat = Combat{};
    }
}

void Room::update(float dt, Vector2 movement, Vector2 mouse, bool roll, bool swap, bool attack,
                  bool mouseValid, bool useDown, bool drinkPressed) {
    const bool pressed = useDown && !useHeld;
    useHeld = useDown;
    dt = std::clamp(dt,0.f,maxFrameTime);
    // Both direct and confirmed travel finish the same opening animation.
    if (screen==Screen::Descending) {
        gateTime += dt;
        if (gateTime>=gateOpenTime+gateHoldTime) loadFloor(floorNumber+1,false);
        return;
    }
    if (screen!=Screen::Battle) return;
    if (pressed && interact()) return;
    if (confirmStairs) gateTime = std::min(gateOpenTime,gateTime+dt);
    bool wasRolling = player.rolling();
    player.update(dt,movement,mouse,roll && mouseValid,mouseValid);
    if (drinkPressed && !wasRolling) player.drinkPotion();
    if (swap) player.switchWeapon();
    combat.update(dt,player);
    if (attack && mouseValid) player.attack(combat);
    if (confirmStairs && !nearObject()) {
        confirmStairs = false;
        gateTime = 0;
    }

    auto& enemies = combat.enemies;
    auto dead = std::remove_if(enemies.begin(),enemies.end(),
                               [](const auto& e) { return e->hp==0; });
    int defeated = static_cast<int>(enemies.end()-dead);
    kills += defeated;
    enemies.erase(dead,enemies.end());
    if (player.health()==0) {
        screen = Screen::Defeat;
        encounterActive = false;
        combat = Combat{};
    } else if (encounterActive && defeated>0) {
        if (enemies.empty()) finishEncounter();
        awardKills(defeated);
    }
}
