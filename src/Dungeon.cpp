#include "Dungeon.h"
#include <random>
#include <stdexcept>
#include <string_view>

namespace Dungeon {
namespace {
struct Branch {
    int parent;
    char direction;
    Kind kind;
};

struct Blueprint {
    std::string_view path;
    Kind exit;
    std::vector<Branch> branches;
};

// V1 section 3.1. Build the main path first, then branches in listed order.
using K = Kind;
const Blueprint plans[floorCount] = {
    {"EES", K::Stairs, {{1,'N',K::Chest}, {2,'N',K::Shrine}}},
    {"NEN", K::Stairs, {{1,'W',K::Shrine}, {2,'E',K::Chest}}},
    {"ENN", K::Stairs, {{1,'S',K::Battle}, {4,'E',K::Chest}, {2,'E',K::Shrine}}},
    {"SEE", K::Stairs, {{1,'W',K::Elite}, {2,'N',K::Shrine}, {2,'S',K::Chest}}},
    {"EENE", K::Boss, {{1,'N',K::Battle}, {5,'N',K::Shrine}, {2,'S',K::Chest}}},
    {"WNNE", K::Stairs, {{1,'S',K::Chest}, {2,'W',K::Elite}, {3,'W',K::Shrine}}},
    {"NENN", K::Stairs, {{1,'W',K::Battle}, {5,'N',K::Chest}, {2,'S',K::Battle}, {7,'E',K::Shrine}}},
    {"ESSE", K::Stairs, {{1,'N',K::Battle}, {5,'E',K::Shrine}, {3,'W',K::Elite}, {2,'E',K::Chest}}},
    {"EENNW", K::Stairs, {{1,'S',K::Battle}, {6,'E',K::Chest}, {2,'E',K::Battle}, {8,'N',K::Shrine}}},
    {"SWSWS", K::Boss, {{1,'E',K::Battle}, {6,'E',K::Shrine}, {2,'W',K::Battle}, {8,'W',K::Chest}}}
};

int directionIndex(char letter, Transform transform) {
    constexpr std::string_view compass = "NESW";
    auto index = compass.find(letter);
    if (index == std::string_view::npos) throw std::logic_error("Invalid door direction");
    int d = static_cast<int>(index);
    if (transform.mirror) d = (4 - d) % 4;
    return (d + transform.quarterTurns) % 4;
}

void addRoom(Floor& floor, Branch step, Transform transform, bool mainPath) {
    constexpr int dx[]{0, 1, 0, -1};
    constexpr int dy[]{-1, 0, 1, 0};
    const int d = directionIndex(step.direction, transform);
    const int id = static_cast<int>(floor.rooms.size());
    Room& parent = floor.rooms.at(step.parent);
    Room child{id, parent.x + dx[d], parent.y + dy[d], step.kind};
    for (const Room& existing : floor.rooms) {
        if (existing.x == child.x && existing.y == child.y)
            throw std::logic_error("Overlapping dungeon rooms");
    }
    // Adjacency alone never creates a door.
    parent.neighbors[d] = id;
    child.neighbors[(d + 2) % 4] = parent.id;
    if (mainPath) parent.nextOnMainPath = id;
    floor.rooms.push_back(child);
}
}

Floor generate(int floorNumber, Transform transform) {
    if (floorNumber < 1 || floorNumber > floorCount) throw std::out_of_range("Invalid floor");
    if (transform.quarterTurns < 0 || transform.quarterTurns > 3)
        throw std::invalid_argument("Expected zero to three quarter turns");
    const auto& plan = plans[floorNumber - 1];
    Floor floor{floorNumber, static_cast<int>(plan.path.size()), {}};
    floor.rooms.push_back({0, 0, 0, Kind::Entrance});
    for (int i = 0; i < floor.exitId; ++i) {
        Kind kind = i + 1 == floor.exitId ? plan.exit : Kind::Battle;
        addRoom(floor, {i, plan.path[i], kind}, transform, true);
    }
    for (const Branch& branch : plan.branches) addRoom(floor, branch, transform, false);
    return floor;
}

Floor generateSeeded(int floorNumber, std::uint32_t runSeed) {
    // A floor's orientation does not depend on the order of generation.
    std::seed_seq seed{runSeed, static_cast<std::uint32_t>(floorNumber)};
    std::mt19937 rng(seed);
    const int variant = int(rng() % 8);
    return generate(floorNumber, {variant % 4, variant >= 4});
}
}
