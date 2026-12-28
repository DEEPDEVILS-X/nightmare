#pragma once
#include "Balance.h"
#include "Shrine.h"
#include "Watcher.h"
#include <algorithm>
#include <cmath>

namespace Art {
constexpr Color ink{3, 8, 19, 255};
constexpr Color bone{255, 246, 215, 255};
constexpr Color mint{66, 255, 218, 255};
constexpr Color fire{255, 84, 42, 255};
constexpr Color ember{255, 170, 69, 255};
constexpr Color stone{35, 67, 89, 255};
constexpr Color deep{9, 22, 40, 255};



inline void bricks(int floor,float eventTime) {
    Shrine::backdrop(floor,eventTime);
    if (floor == 5) Watcher::hall();
}

inline void frame(int floor, bool unlocked, int look, float time, float eventTime) {
    if (floor <= 4) Shrine::doorway(unlocked, look, time, floor==1 ? eventTime : -1.f);
}

inline void gate(float opening) {
    Shrine::exitGate(opening);
}
}
