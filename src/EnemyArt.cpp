#include "EnemyArt.h"
#include "PixelArt.h"
#include "raymath.h"

namespace Art {
namespace {
constexpr Color wine{103,19,38,255}, muscle{183,43,55,255}, wet{255,118,102,255};
constexpr Color ivory{255,224,172,255}, root{187,121,92,255};

// Local coordinates follow the locked attack axis, never the mouse.
struct Body {
    Vector2 center, axis;
    bool flash;
    Vector2 point(float x,float y) const {
        return {std::round(center.x+x*axis.x-y*axis.y),std::round(center.y+x*axis.y+y*axis.x)};
    }
    void joint(float x,float y,float r,Color color) const {
        DrawPoly(point(x,y),8,r,0,flash && !ColorIsEqual(color,ink) ? WHITE : color);
    }
    void link(float x,float y,float u,float v,float w,Color color) const {
        Vector2 a=point(x,y), b=point(u,v);
        DrawLineEx(a,b,w+3,ink);
        DrawLineEx(a,b,w,flash?WHITE:color);
    }
};

void crawler(const Enemy& e) {
    Body b{e.center,e.aim,e.flash>0};
    bool closing=e.phase==Phase::Windup;
    float gap=closing ? 1.f : 8.f;
    for (float s : {-1.f,1.f}) {
        for (int i=0;i<3;++i) {
            float x=-9.f+i*8, k=x-4+i*3, y=(i==1?16.f:12.f)*s;
            float foot=i==0?-18.f:i==1?-6.f:13.f;
            b.link(x,4*s,k,y,5,muscle);
            b.link(k,y,foot,(i==1?21.f:16.f)*s,3,root);
            b.joint(k,y,3,muscle);
            b.joint(k-1,y-1,1.6f,wet);
        }
    }
    for (int i=0;i<3;++i) {
        float x=-10.f+i*7, r=i==1?11.f:9.f;
        b.joint(x,0,r+1,ink);
        b.joint(x,0,r,wine);
        b.joint(x+1,-1,r-2,muscle);
        b.joint(x-1,-4,2,wet);
        b.joint(x+2,-5,1,ivory);
    }
    b.joint(10,0,8,ink);
    b.joint(10,0,6,wine);
    b.joint(11,0,4,ink);
    for (float s : {-1.f,1.f}) {
        b.joint(6,7*s,3,ink);
        b.joint(7,7*s,1.5f,ivory);
        b.link(11,6*s,16,8*s,5,root);
        b.link(16,8*s,21,gap*s,3,ivory);
        b.joint(16,8*s,2.4f,ivory);
        if (closing) {
            b.link(9,3*s,14,1*s,2,ivory);
            b.joint(10,3*s,1,WHITE);
        }
    }
}

void floatingEye(const Enemy& e) {
    Body b{e.center,{1,0},e.flash>0};
    for (int i=-2;i<=2;++i) {
        float x=5.f*i, y=14.f-std::abs(i)*2;
        b.link(x,4,x+3,y,3,muscle);
        b.link(x+3,y,x-1,y+5,2,wet);
        b.joint(x-1,y+5,1.5f,root);
    }
    b.joint(0,-5,18,ink);
    b.joint(0,-5,16,root);
    b.joint(-1,-7,14,ivory);
    b.joint(-3,-9,10,bone);
    for (int i=0;i<7;++i) {
        Vector2 dir=Vector2Rotate({1,0},i*2*PI/7);
        Body vein{b.point(0,-5),dir,b.flash};
        for (int j=0;j<9;++j) {
            float offset=j<3?0.f:j<6?2.f:1.f;
            vein.joint(15.f-j,offset,1.1f,muscle);
            if (j>4) vein.joint(15.f-j,6.f-j,1,wine);
        }
    }
    Body iris{b.point(e.aim.x*5,-5+e.aim.y*5),{1,0},b.flash};
    bool locked=e.phase==Phase::Locked;
    iris.joint(0,0,10,ink);
    iris.joint(0,0,9,locked?fire:muscle);
    iris.joint(0,0,locked?5.f:7.f,wine);
    if (locked) iris.link(0,-7,0,7,1,ink);
    else iris.joint(0,0,5,ink);
    iris.joint(-3,-4,1.8f,WHITE);
}
} // namespace

void drawCreature(const Enemy& e) {
    if (e.elite) {
        DrawRing(e.center,e.hitRadius+1,e.hitRadius+6,0,360,32,ink);
        DrawRing(e.center,e.hitRadius+2,e.hitRadius+5,0,360,32,ivory);
        int x=int(e.center.x),y=int(e.center.y)-35;
        DrawRectangle(x-14,y,28,5,root);
        for (int i=-1;i<=1;++i) {
            DrawRectangle(x+11*i-3,y-9,6,12,ivory);
            DrawRectangle(x+14*i-2,y-13,4,6,ivory);
        }
    }
    if (e.ranged) floatingEye(e);
    else crawler(e);
}
}
