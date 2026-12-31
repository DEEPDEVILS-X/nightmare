#pragma once
#include <array>
#include <cstdint>
#include <vector>

enum class Upgrade;

namespace Dungeon {
constexpr int floorCount = 10;
constexpr int noRoom = -1;
enum class Direction { North, East, South, West };
enum class Kind { Entrance, Battle, Chest, Shrine, Elite, Stairs, Boss };

struct Room {
    int id;
    int x, y; // East increases x, south increases y.
    Kind kind;
    std::array<int, 4> neighbors{noRoom, noRoom, noRoom, noRoom};
    int nextOnMainPath = noRoom;
    bool visited = false;
    bool cleared = false;
    bool claimed = false;
    std::vector<Upgrade> shrineOffers;
    std::vector<Upgrade> chestOffers;
    std::size_t masteryTarget=0;
    bool eliteShrine=false;

    // Preserve the encounter kind for XP and revisit checks.
    Kind objectKind() const {
        if (kind!=Kind::Elite || !cleared) return kind;
        return eliteShrine ? Kind::Shrine : Kind::Chest;
    }

    int neighbor(Direction direction) const {
        return neighbors[static_cast<int>(direction)];
    }
};

struct Floor {
    int number;
    int exitId;
    std::vector<Room> rooms; // The index is the room ID. Entrance is always 0.
};

struct Transform {
    int quarterTurns = 0;
    bool mirror = false; // Reflect east/west first, then rotate clockwise.
};

Floor generate(int floorNumber, Transform transform = {});
Floor generateSeeded(int floorNumber, std::uint32_t runSeed);
}
