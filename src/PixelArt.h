#pragma once
#include "Balance.h"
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

// Each row is a strip of pixels. Dots leave the floor visible.
constexpr const char* diver[] = {
    "....#####....",
    "...#wwwww#...",
    "..#wwwwwww#..",
    ".#wwwssswww#.",
    ".#ww#####ww#.",
    ".#w##aaa##w#.",
    ".#ws##a##sw#.",
    "..#wwsssww#..",
    ".#wwwaaawww#.",
    "#wsswwawwwsw#",
    "#s#wwwwwww#s#",
    ".#wws###sww#.",
    ".###.....###."
};
constexpr const char* jaws[] = {
    ".#.........#.",
    "#a#..###..#a#",
    "#wa##aaa##aw#",
    "#swaaaaaaaws#",
    ".#aa#####aa#.",
    ".#a##www##a#.",
    "#sa##waw##as#",
    "#saa#####aas#",
    "#as#aaaaa#sa#",
    "#a##s###s##a#",
    "#w#.#s#s#.#w#",
    ".#a#.#.#.#a#.",
    "..##.....##.."
};
constexpr const char* bell[] = {
    ".....###.....",
    "....#awa#....",
    "...#aswsa#...",
    "..#asswssa#..",
    ".#assaaassa#.",
    "#aaa#####aaa#",
    "#as##www##sa#",
    ".#aa#####aa#.",
    "..#saaaaas#..",
    ".#a#s#a#s#a#.",
    ".#s#a#a#a#s#.",
    "#s.#s#.#s#.s#",
    ".#..#...#..#."
};

inline void sprite(Vector2 p, const char* const* rows, Color accent, Color shade, bool hit) {
    for (int y = 0; y < 13; ++y) {
        for (int x = 0; x < 13; ++x) {
            char c = rows[y][x];
            if (c == '.') continue;
            Color color = c == '#' ? ink : hit ? WHITE : c == 'a' ? accent : c == 's' ? shade : bone;
            DrawRectangle(int(p.x) + x * 3 - 19, int(p.y) + y * 3 - 19, 3, 3, color);
        }
    }
}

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

inline void bricks() {
    using Balance::room;
    DrawRectangleRec(room, deep);
    for (int row = 0; row < 12; ++row) {
        for (int col = 0; col < 13; ++col) {
            int x = int(room.x) + 96 * col - (row % 2) * 48;
            int y = int(room.y) + row * 48;
            int seed = (row * 71 + col * 37 + row * col * 13) % 23;
            Color slab = seed < 9 ? Color{14, 33, 54, 255} : Color{13, 30, 51, 255};
            DrawRectangle(x+2, y+2, 94, 46, slab);
            DrawRectangle(x+4, y+2, 90, 2, Color{21, 43, 63, 255});
            DrawRectangle(x+2, y+2, 2, 42, Color{18, 38, 58, 255});
            if (seed < 6) {
                for (int i=0; i<4; ++i)
                    DrawRectangle(x+20+seed*7+i*4, y+2+i*4, 4, 4, deep);
            }
            DrawRectangle(x+8+seed*3, y+22+seed%4*4, 6, 2, Color{20, 42, 62, 255});
        }
    }
    for (int i=0; i<4; ++i) {
        float pad = float(i*8);
        DrawRectangleLinesEx({room.x+pad,room.y+pad,room.width-2*pad,room.height-2*pad},8,Fade(ink,0.42f-i*0.1f));
    }
}

inline void frame() {
    using Balance::room;
    DrawRectangleLinesEx({room.x-6,room.y-6,room.width+12,room.height+12},4,stone);
    DrawRectangleLinesEx(room,2,Color{53,107,121,255});
    for (int x : {32,1248}) {
        DrawRectangle(x-9,92,18,568,deep);
        DrawRectangle(x-3,92,6,568,stone);
        for (int y : {104,240,376,512,648}) {
            DrawRectangle(x-16,y-18,32,36,stone);
            DrawRectangle(x-12,y-14,24,28,ink);
            DrawRectangle(x-6,y-10,12,20,Color{24,110,124,255});
            DrawRectangle(x-3,y-6,6,12,mint);
        }
    }
    for (int x : {60,1220}) for (int y : {92,660}) {
        DrawPoly({float(x),float(y)},4,10,0,stone);
        DrawPoly({float(x),float(y)},4,5,0,mint);
    }
}

inline void gate(float openness, int look) {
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
