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

#if !defined(NDEBUG) || defined(EXPLORATION_TEST)
void Room::previewFloor() {
    player = Player{};
    selected = -1;
    kills = 0;
    floorNumber = 1;
    map = Dungeon::generate(floorNumber);
    useHeld = false;
    enterRoom(0, playerSpawn);
    screen = Screen::Battle;
}
#endif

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
    auto kind = currentRoom().kind;
    return (kind == Dungeon::Kind::Chest || kind == Dungeon::Kind::Shrine) &&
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
    if (nearObject()) showingNote = true;
    return false;
}

void Room::enterRoom(int id, Vector2 spawn) {
    roomId = id;
    auto& destination = map.rooms.at(id);
    destination.visited = true;
    showingNote = false;
    combat = Combat{};
    encounterActive = destination.kind == Dungeon::Kind::Battle && !destination.cleared;
    assert(insideRoom(spawn, radius));
    player.enterRoom(spawn, encounterActive);
    if (!encounterActive) return;

    auto points = spawnPoints;
    std::stable_sort(points.begin(), points.end(), [spawn](Vector2 a, Vector2 b) {
        return Vector2DistanceSqr(a, spawn) > Vector2DistanceSqr(b, spawn);
    });
    combat.enemies.push_back(std::make_unique<Chaser>(points[0]));
    if (id == 2) combat.enemies.push_back(std::make_unique<Shooter>(points[1]));
    for (const auto& enemy : combat.enemies)
        assert(insideRoom(enemy->center, enemy->hitRadius));
    combat.update(0, player);
}
