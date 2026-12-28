#pragma once
#include "Balance.h"

namespace Layout {
constexpr Rectangle arena{264, 76, 800, 600};
constexpr Vector2 center{arena.x + arena.width/2, arena.y + arena.height/2};
constexpr float zoom = arena.width / Balance::room.width;
static_assert(arena.width * Balance::room.height == arena.height * Balance::room.width);
constexpr Camera2D camera{center, Balance::playerSpawn, 0, zoom};

constexpr Rectangle minimap{5, 24, 211, 211};
constexpr Rectangle hp{8, 254, 204, 78};
constexpr Rectangle inventory{8, 344, 204, 42};
constexpr Rectangle experience{8, 398, 204, 72};
constexpr Rectangle status{1116, 76, 156, 340};
constexpr Rectangle overlay{344, 100, 592, 548};
constexpr Rectangle bossBar{400, 696, 480, 20};
constexpr int trim = 44;
constexpr int doorWidth = 64;
constexpr Vector2 north{center.x, arena.y};
constexpr Vector2 east{arena.x + arena.width, center.y};
constexpr Vector2 south{center.x, arena.y + arena.height};
constexpr Vector2 west{arena.x, center.y};
// Wall slots outside the collision rectangle, ordered north, east, south, west.
constexpr std::array<Rectangle, 4> doorSlots{{
    {north.x-doorWidth/2, north.y-16, doorWidth, 16},
    {east.x, east.y-doorWidth/2, trim, doorWidth},
    {south.x-doorWidth/2, south.y, doorWidth, 16},
    {west.x-trim, west.y-doorWidth/2, trim, doorWidth}
}};
constexpr int wallX(int side) {
    return side < 0 ? int(west.x)-trim/2 : int(east.x)+trim/2;
}
}
