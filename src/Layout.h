#pragma once
#include "Balance.h"

namespace Layout {
constexpr Rectangle minimap{32, 24, 264, 264};
constexpr Rectangle hp{24, 312, 256, 80};
constexpr Rectangle inventory{24, 410, 256, 48};
constexpr Rectangle status{1004, 92, 252, 430};
constexpr Rectangle overlay{344, 100, 592, 548};
constexpr Rectangle bossBar{400, 680, 480, 28};
constexpr int trim = 60;
constexpr int doorWidth = 88;
constexpr Vector2 north = Balance::roomPoint(.5f, 0);
constexpr Vector2 east = Balance::roomPoint(1, .5f);
constexpr Vector2 south = Balance::roomPoint(.5f, 1);
constexpr Vector2 west = Balance::roomPoint(0, .5f);
// These slots sit outside the collision rectangle. Only the existing exit is active.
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
