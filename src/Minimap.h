#pragma once
#include "Dungeon.h"
#include "Layout.h"
#include <optional>

struct Room;
namespace Minimap {
constexpr auto panel = Layout::minimap;
constexpr Vector2 center{panel.x + panel.width/2, panel.y + panel.height/2};
constexpr float defaultStep = 30;
constexpr float cellSize = 15 * 1.58113883f; // sqrt(2.5) per side
constexpr float margin = 5;

struct Cell {
    Vector2 position;
    bool visited, cleared, claimed;
    std::optional<Dungeon::Kind> icon;
};

struct Passage {
    int from, to;
    bool locked;
};

struct View {
    float size;
    std::vector<Cell> cells; // Indexed by room ID.
    std::vector<Passage> passages;
    Vector2 tip, left, right;
};

View project(const Dungeon::Floor& floor, int currentId, Vector2 position, Vector2 facing, bool locked);
View build(const Room& game);
void draw(const View& view);
}
