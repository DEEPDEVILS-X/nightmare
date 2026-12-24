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

// Column clipping keeps the pupil inside the stepped eyelids as they close.
inline void eye(int x, int y, int scale, float open, int look, float pupil, Color iris, Color sclera) {
    for (int i = -12; i <= 12; ++i) {
        int curve = i*i / 24;
        int h = int((6 - curve) * open);
        int left = x + i * scale - scale / 2;
        int lid = y + int((1-open)*(3-curve)*scale);
        DrawRectangle(left, lid - (h+1)*scale, scale, (2*h+2)*scale, iris);
        if (h == 0) continue;
        DrawRectangle(left, lid - h*scale, scale, 2*h*scale, sclera);
        int d = std::abs(i - look);
        if (d > 4) continue;
        int r = std::min(h, d == 4 ? 2 : d == 3 ? 4 : 5);
        DrawRectangle(left, lid-r*scale, scale, 2*r*scale, iris);
        int slit = std::min(r, std::max(1, int(4*pupil)));
        if (d <= int(1.5f*pupil)) DrawRectangle(left, lid-slit*scale, scale, 2*slit*scale, ink);
        if (i == look - 2 && r >= 3) DrawRectangle(left, lid-3*scale, scale, scale, WHITE);
    }
}

inline void bricks(int floor) {
    Shrine::backdrop(floor == 5 ? 4 : floor);
    if (floor == 5) Watcher::hall();
}

inline void frame(int floor, float openness, int look, float time) {
    if (floor <= 4) Shrine::doorway(openness, look, time);
}

inline void gate(int floor, float openness, int look) {
    if (floor <= 4) return Shrine::exitGate();
    DrawRectangle(558,300,164,168,ink);
    for (int side : {-1,1}) {
        int x = 640+side*76;
        DrawRectangle(x-12,312,24,146,stone);
        DrawRectangle(x-6,314,12,140,deep);
        for (int y : {314,356,398,440}) DrawRectangle(x-16,y,32,6,stone);
        for (int i=0;i<7;i++) {
            int dx=76-i*10;
            DrawRectangle(640+side*dx-12,306-i*10,24,16,stone);
            DrawRectangle(640+side*dx-7,312-i*10,14,4,Color{57,140,152,255});
        }
    }
    DrawRectangle(628,235,24,26,stone);
    DrawPoly({640,248},4,7,0,mint);
    eye(640,333,4,openness,look,1,mint,bone);
    for (int i=-2; i<=2; ++i)
        DrawRectangle(638+i*17,355-i*i*2,4,12-std::abs(i)*3,stone);
    for (int i=0;i<6;i++) {
        int half=16+i*12;
        DrawRectangle(640-half,389+i*14,2*half,12,stone);
        DrawRectangle(640-half,389+i*14,2*half,3,Color{64,161,167,255});
    }
}
}
