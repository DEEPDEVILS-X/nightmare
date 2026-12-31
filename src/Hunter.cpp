#include "Hunter.h"
#include "PixelArt.h"
#include "raymath.h"

namespace Art {
namespace {
constexpr Color steel{121,174,202,255};
constexpr Color brass{246,178,83,255};
constexpr Color leather{148,75,50,255};
constexpr Color edge{220,255,250,255};

// Each layer uses the same two-pixel grid, anchored at the player's center.
constexpr const char* hood[] = {
    "....######",
    "..##aaaaaa##",
    ".#aabbbbbbba#",
    "..##bbbbbbaaa#",
    "...#cbbba####a#",
    "..#bbcba######",
    ".#accca###mW##",
    "..##cca##mWm##",
    "....#cca##m##",
    "...#abbca###",
    "....##bcba#",
    "......####"
};
constexpr const char* coat[] = {
    ".....######",
    "....#abbccc#",
    "...#abcbccdc#",
    "..#bc#cbbcd#",
    "..#cll#ccc#",
    "...#ll#ggg#",
    "..#cdddgdg#",
    ".#bbcc#ggg#",
    "#bbcdd#cdc#",
    "###dd#cbbb#",
    "...##.#####"
};
constexpr const char* tails[] = {
    ".....#####.....##",
    "..###abbbb#####ba#",
    ".#ab###ccbbbbbbbc#",
    ".##....##ccbbbccc#",
    ".........##ccccdd#",
    ".....####abbbccd#",
    "...##abbbbbcccd#",
    "..#abbbcccdd##d#",
    ".#abcc##d###.##",
    "#bc##.#d#",
    "##...##"
};

Color pigment(char c) {
    switch (c) {
    case 'a': return steel;
    case 'b': return {72,111,145,255};
    case 'c': return {42,64,92,255};
    case 'd': return {25,30,49,255};
    case 'l': return leather;
    case 'g': return brass;
    case 'm': return mint;
    case 'W': return edge;
    default: return ink;
    }
}

template<int N>
void layer(const char* const (&rows)[N], Vector2 p, int x, int y, int side, bool hit) {
    for (int j=0;j<N;++j) {
        for (int i=0;rows[j][i];++i) {
            char c=rows[j][i];
            if (c=='.') continue;
            int px=int(p.x)+side*(x+2*i+1)-1;
            DrawRectangle(px,int(p.y)+y+2*j,2,2,hit && c!='#' ? WHITE : pigment(c));
        }
    }
}

// Local weapon coordinates: forward follows the unmirrored attack direction.
struct WeaponPose {
    Vector2 origin, aim;
    Vector2 at(float forward,float cross) const {
        return {origin.x+forward*aim.x-cross*aim.y,origin.y+forward*aim.y+cross*aim.x};
    }
    void line(float x,float y,float u,float v,float w,Color color) const {
        DrawLineEx(at(x,y),at(u,v),w,color);
    }
    void draw(WeaponId id) const {
        if (id==WeaponId::HolySword) {
            line(10,0,52,0,10,ink);
            line(12,0,51,0,7,GOLD);
            line(22,0,54,0,3,WHITE);
            line(19,-11,19,11,4,brass);
            DrawCircleV(at(19,0),4,WHITE);
        } else if (id==WeaponId::BellHammer) {
            line(6,0,46,0,6,brass);
            line(43,-16,43,16,20,ink);
            line(43,-15,43,15,16,edge);
            line(43,-8,43,8,17,brass);
            DrawCircleV(at(43,0),5,GOLD);
        } else if (id==WeaponId::TwinBlades) {
            for (float sign : {-1.f,1.f}) {
                line(8,3*sign,34,12*sign,7,ink);
                line(12,4*sign,36,13*sign,4,VIOLET);
                line(17,2*sign,14,12*sign,3,edge);
            }
        } else if (id==WeaponId::Spear) {
            line(-14,0,63,0,7,ink);
            line(-14,0,63,0,3,brass);
            DrawTriangle(at(81,0),at(56,-7),at(56,7),edge);
            line(56,0,77,0,2,mint);
        } else if (id==WeaponId::SoulWheel) {
            DrawRing(at(23,0),9,17,0,360,24,ink);
            DrawRing(at(23,0),11,15,0,360,24,mint);
            DrawPoly(at(23,0),6,6,0,brass);
        } else if (id==WeaponId::Scythe) {
            line(8,0,48,0,7,ink);
            line(9,0,47,0,3,brass);
            line(39,-6,48,3,9,ink);
            line(48,3,45,17,8,ink);
            line(45,17,33,26,5,ink);
            line(39,-6,48,3,5,edge);
            line(48,3,45,17,5,mint);
            line(45,17,33,26,2,mint);
        } else if (id==WeaponId::Ricochet) {
            line(9,0,40,0,12,ink);
            line(10,0,40,0,7,brass);
            line(36,0,42,0,9,GOLD);
        } else if (id==WeaponId::Crossbow || id==WeaponId::BlastCrossbow) {
            line(7,0,40,0,10,ink);
            line(7,0,40,0,6,leather);
            for (float side : {-1.f,1.f}) {
                line(36,0,29,18*side,6,ink);
                line(36,0,29,18*side,3,brass);
                line(29,18*side,13,0,1,edge);
            }
            line(13,0,44,0,2,mint);
            DrawTriangle(at(48,0),at(41,-4),at(41,4),id==WeaponId::BlastCrossbow ? ORANGE : mint);
        } else if (Balance::baseWeapon(id).ranged()) bow();
        else sword();
    }
    void sword() const {
        line(14,0,46,0,6,ink);
        DrawTriangle(at(51,0),at(45,-3),at(45,3),ink);
        line(22,0,46,0,3,mint);
        line(23,-0.6f,46,-0.6f,1.6f,edge);
        DrawTriangle(at(49,0),at(45,-1.5f),at(45,1.5f),edge);
        line(22,-7,22,7,5,ink);
        line(22,-6,22,6,2.5f,brass);
    }
    void bow() const {
        for (float s : {-1.f,1.f}) {
            line(10,0,14,19*s,2,ink);
            line(10,0,14,19*s,1,edge);
            line(14,19*s,22,11*s,6,ink);
            line(22,12*s,25,0,6,ink);
            line(14,19*s,22,11*s,3,brass);
            line(22,12*s,25,0,3,leather);
            line(22,10*s,24,5*s,2,brass);
        }
        line(10,0,34,0,4,ink);
        line(10,0,34,0,2,mint);
        DrawTriangle(at(42,0),at(32,-6),at(32,6),ink);
        DrawTriangle(at(40,0),at(33,-4),at(33,4),mint);
    }
};

void dodge(Vector2 p, Vector2 roll, int side, WeaponId id, bool hit) {
    // Crouched silhouette: tucked knee, trailing boot and a planted palm.
    auto point=[&](int x,int y) { return Vector2{p.x+side*x,p.y+y}; };
    auto limb=[&](int x,int y,int u,int v,float w,Color c) {
        DrawLineEx(point(x,y),point(u,v),w+3,ink);
        DrawLineEx(point(x,y),point(u,v),w,hit?WHITE:c);
    };
    limb(-4,6,-21,12,5,pigment('c'));
    limb(-21,12,-27,10,4,leather);
    limb(-3,6,6,10,6,pigment('b'));
    limb(6,10,2,16,5,leather);
    limb(2,16,10,16,3,leather);
    layer(tails,p,-41,-14-int(roll.y*8),side,hit);
    layer(coat,p,-20,-6,side,hit);
    limb(5,5,17,15,4,pigment('b'));
    limb(16,15,23,16,3,leather);
    // Keep the held weapon low behind the back, separate from attack effects.
    Vector2 back=Vector2Normalize({-float(side),-0.16f-0.55f*roll.y});
    WeaponPose held{point(3,5),back};
    held.draw(id);
    bool bow=Balance::baseWeapon(id).ranged();
    Vector2 grip=held.at(bow?24.f:18.f,0);
    DrawLineEx(point(-4,2),grip,7,ink);
    DrawLineEx(point(-4,2),grip,4,hit?WHITE:pigment('c'));
    DrawCircleV(grip,3,hit?WHITE:leather);
    layer(hood,p,-6,-12,side,hit);
}
} // namespace

void carvedHood(int x, int y, int side) {
    for (int j=0;j<12;++j) {
        for (int i=0;hood[j][i];++i) {
            char c=hood[j][i];
            if (c=='.') continue;
            Color color=c=='a' ? Color{132,130,146,255} :
                        c=='b' ? Color{76,73,94,255} :
                        c=='c' ? Color{47,38,57,255} : ink;
            DrawRectangle(x+side*(i-7)*3-1,y+(j-6)*3,3,3,color);
        }
    }
}

void hunter(Vector2 p, Vector2 aim, Vector2 blade, Vector2 roll, WeaponId id, bool hit,
            float time, float stride) {
    bool bow=Balance::baseWeapon(id).ranged();
    int side=aim.x<0 ? -1 : 1;
    if (roll.x!=0 || roll.y!=0) {
        dodge(p,roll,roll.x==0 ? side : roll.x<0 ? -1 : 1,id,hit);
        return;
    }
    float step=std::sin(stride*2*PI/64);
    int bob=stride>0 ? int(std::abs(step)*1.8f) : (std::sin(time*3)>0 ? 1 : 0);
    layer(tails,p,-34,-9-bob,side,hit);
    for (int s : {-1,1}) {
        Vector2 hip{p.x+s*4,p.y+6};
        Vector2 boot{p.x+s*(10-5*std::abs(step)),p.y+16-std::max(0.f,s*step*4)};
        Vector2 toe{boot.x+side*5,boot.y};
        DrawLineEx(hip,boot,8,ink);
        DrawLineEx(hip,boot,4,hit?WHITE:leather);
        DrawLineEx(boot,toe,6,ink);
        DrawLineEx(boot,toe,2,hit?WHITE:leather);
    }
    layer(coat,p,-16,-8-bob,side,hit);
    WeaponPose weapon{p,blade};
    if (bow) weapon.origin=weapon.at(4,0);
    float grip=bow ? 24.f : 18.f;
    Vector2 hand=weapon.at(grip,0);
    Vector2 shoulder{p.x+side*4,p.y+1};
    DrawLineEx(shoulder,hand,9,ink);
    DrawLineEx(shoulder,hand,5,hit?WHITE:pigment('b'));
    weapon.draw(id);
    DrawCircleV(hand,4,ink);
    DrawCircleV(hand,3,hit?WHITE:leather);
    layer(hood,p,-14,-20-bob,side,hit);
}
}
