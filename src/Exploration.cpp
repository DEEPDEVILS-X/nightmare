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

void Room::testBoss(int number,int build) {
    assert(number==5 || number==floorCount);
    beginRun(number);
    if (!build) return;
    const int layers=number==5 ? 1 : 2;
    auto grant=[&](Upgrade choice) {
        for (int i=0;i<layers;++i) player.upgrade(choice);
    };
    if (build==1) {
        player.upgrade(Upgrade::TwinBlades);
        grant(Upgrade::Haste);
        grant(Upgrade::Leech);
        grant(Upgrade::Bell);
    } else if (build==2) {
        player.upgrade(Upgrade::Ricochet);
        grant(Upgrade::Spread);
        player.specialize(player.current(true).number,layers);
        grant(Upgrade::BloodBurst);
    } else if (build==3) {
        player.upgrade(Upgrade::HolySword);
        player.upgrade(Upgrade::PoisonBow);
        grant(Upgrade::Soul);
        grant(Upgrade::Corrosion);
        grant(Upgrade::Mirror);
    }
}
#endif

void Room::beginRun(int number) {
    runSeed = rng();
    player = Player(runSeed);
    experience = {};
    levelChoices.clear();
    levelTarget=misses=masteryCycle=0;
    afterLevel = Screen::Battle;
    kills = 0;
    useHeld = false;
    loadFloor(number, number==5 || number==floorCount);
}

void Room::loadFloor(int number, bool atBoss) {
    gateTime = 0;
    floorNumber = number;
#ifdef FIXED_LAYOUT
    map = Dungeon::generate(number,testLayout);
#elif defined(NDEBUG)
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
    wave={};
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
    wave={};
    confirmStairs = false;
    combat = Combat{};
    using Dungeon::Kind;
    auto kind = destination.kind;
    encounterActive = !destination.cleared &&
        (kind==Kind::Battle || kind==Kind::Boss || kind==Kind::Elite);
    assert(insideRoom(spawn, radius));
    player.enterRoom(spawn, encounterActive);
    if (!encounterActive) return;

    int count=guards[floorNumber-1], shooters=1;
    if (kind==Kind::Battle) {
        int index=0;
        for (int i=0;i<id;++i)
            if (map.rooms[i].kind==Kind::Battle) ++index;
        const auto& floor=battles[floorNumber-1];
        assert(index<6 && floor[index]>0);
        int total=floor[index];
        count=total<=6 ? total : (total+1)/2;
        shooters=(floorNumber==1 && index==0) ? 0 : (count+1)/3;
        if (total>count) {
            wave.count=total-count;
            bool last=index==5 || floor[index+1]==0;
            wave.shooters=std::min(wave.count-1,(wave.count+1)/3+(floorNumber>=7 && last));
        }
    } else {
        wave.count=1;
        wave.leader=true;
    }
    spawnGroup(selectSpawns(count,0),shooters,false);
}

std::vector<Vector2> Room::selectSpawns(int count,unsigned attempt) const {
    auto grid=spawnPoints;
    std::seed_seq seed{runSeed,unsigned(floorNumber),unsigned(roomId),attempt};
    std::mt19937 random(seed);
    std::shuffle(grid.begin(),grid.end(),random);
    auto distance=[&](Vector2 p){ return Vector2DistanceSqr(p,player.position()); };
    std::stable_sort(grid.begin(),grid.end(),[&](Vector2 a,Vector2 b){return distance(a)>distance(b);});
    std::vector<Vector2> points;
    auto consider=[&](Vector2 p) {
        if (int(points.size())>=count || !insideRoom(p,bossRadius+doorReach) ||
            distance(p)<spawnDistance*spawnDistance) return;
        for (auto other:points)
            if (Vector2DistanceSqr(other,p)<spawnSpacing*spawnSpacing) return;
        points.push_back(p);
    };
    for (auto p:grid) consider(p);
    if (int(points.size())<count) {
        for (float y=100;y<room.height-90;y+=spawnSpacing)
            for (float x=100;x<room.width-90;x+=spawnSpacing) consider({x,y});
    }
    if (int(points.size())!=count) throw std::logic_error("Insufficient safe spawn positions");
    return points;
}

void Room::spawnGroup(const std::vector<Vector2>& points,int shooters,bool leader) {
    assert(combat.enemies.empty() && !points.empty());
    if (leader && currentRoom().kind==Dungeon::Kind::Boss) {
        auto type=floorNumber==floorCount ? Boss::Type::BlindLord : Boss::Type::Watcher;
        combat.enemies.push_back(std::make_unique<Boss>(player.position(),points.front(),type));
    } else if (leader) {
        auto type=floorNumber==4 ? Elite::Type::Hound :
                  floorNumber==6 ? Elite::Type::Eye : Elite::Type::Executioner;
        combat.enemies.push_back(std::make_unique<Elite>(points.front(),type));
    } else {
        int melee=int(points.size())-shooters;
        for (int i=0;i<melee;++i)
            combat.enemies.push_back(std::make_unique<Chaser>(points[i],floorStats(floorNumber,false)));
        for (int i=0;i<shooters;++i)
            combat.enemies.push_back(std::make_unique<Shooter>(points[melee+i],floorStats(floorNumber,true),i));
    }
    for (auto& e:combat.enemies) e->update(0,player,combat.shots);
}

void Room::warnWave() {
    wave.points=selectSpawns(wave.count,++wave.attempt);
    wave.left=wave.leader ? leaderDelay : waveDelay;
}

void Room::advanceWave(float dt) {
    if (wave.points.empty()) return;
    for (auto p:wave.points) {
        if (Vector2DistanceSqr(player.position(),p)<spawnDistance*spawnDistance) {
            warnWave();
            return;
        }
    }
    wave.left-=dt;
    if (wave.left>1e-6f) return;
    spawnGroup(wave.points,wave.shooters,wave.leader);
    wave={};
}

void Room::finishEncounter() {
    auto& cleared = map.rooms[roomId];
    cleared.cleared = true;
    player.onClear();
    if (cleared.kind==Dungeon::Kind::Elite) {
        if (floorNumber==4) cleared.chestOffers.assign(Balance::houndOptions.begin(),Balance::houndOptions.end());
        if (floorNumber==6) cleared.eliteShrine=true;
        if (floorNumber==8) cleared.chestOffers.assign(Balance::executionerOptions.begin(),Balance::executionerOptions.end());
    }
    encounterActive = false;
    combat.shots.clear();
    combat.arrows.clear();
    combat.pending.clear();
    // Let the final cosmetic pulse fade here. enterRoom resets all combat state.
    if (floorNumber==floorCount && cleared.kind==Dungeon::Kind::Boss) {
        screen = Screen::Victory;
        combat = Combat{};
    }
}

void Room::update(float dt, Vector2 movement, Vector2 mouse, bool roll, bool swap, bool attack,
                  bool mouseValid, bool useDown, bool drinkPressed, bool cycle) {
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
    else if (cycle) player.cycleWeapon();
    combat.update(dt,player,locked());
    advanceWave(dt);
    if (attack && mouseValid) player.attack(combat);
    if (confirmStairs && !nearObject()) {
        confirmStairs = false;
        gateTime = 0;
    }

    settleDeaths();
}
