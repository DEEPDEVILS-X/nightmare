#include "Watcher.h"
#include "Layout.h"
#include "Enemy.h"
#include "PixelArt.h"

namespace Art::Watcher {
namespace {
using namespace Balance;
constexpr Color voidColor{14,7,17,255}, blood{105,27,40,255}, flesh{170,53,49,255};
constexpr Color brass{163,93,61,255}, tarnish{74,47,48,255}, ivory{237,196,149,255};

void seal(Vector2 p, Color metal, Color edge, bool wallSocket=false) {
    DrawCircleV(p,bossRadius-4,voidColor);
    if (!wallSocket) DrawRing(p,30,bossRadius,0,360,72,metal);
    for (int i=0;i<12;++i) {
        float a=i*30.f;
        float r=wallSocket && i==10 ? bossRadius-6 : bossRadius;
        if (wallSocket) DrawRing(p,30,r-2,a-15,a+15,6,metal);
        DrawRing(p,r-6,r,a-8,a+8,4,edge);
        DrawRing(p,31,r-4,a-1,a+2,2,voidColor);
    }
    DrawCircleV(p,31,voidColor);
}

void miniature(int x,int y) {
    constexpr Color red{139,46,44,255}, wax{166,102,61,255};
    for (int side : {-1,1}) {
        for (int i=0;i<6;++i)
            DrawRectangle(x+side*(12-2*i)-2,y-8-i*2,4,4,tarnish);
        DrawRectangle(x+side*12-2,y-7,4,19,blood);
        for (int i=0;i<3;++i) {
            int a=x+side*(17+4*i);
            int h=i==1 ? 10 : 6;
            DrawRectangle(a-1,y+10-h,2,h,tarnish);
            DrawRectangle(a-1,y+6-h,2,4,wax);
        }
    }
    DrawEllipse(x,y-7,8,4,red);
    DrawRectangle(x-1,y-10,2,6,voidColor);
    for (int i=0;i<3;++i)
        DrawRectangle(x-18-i*4,y+11+4*i,36+8*i,2,tarnish);
    DrawRectangle(x-4,y+2,8,7,stone);
    DrawRectangle(x-6,y+6,10,6,deep);
    DrawRectangle(x+1,y+6,2,2,Color{68,125,120,255});
    DrawRectangle(x-4,y+10,8,9,deep);
    DrawLineEx({float(x+4),float(y+12)},{float(x+13),float(y+6)},2,brass);
}

void wallEye() {
    constexpr int x=int(Layout::center.x), y=46;
    for (int i=-80;i<80;i+=4) {
        int h=36-i*i/200;
        DrawRectangle(x+i,y-h-5,4,2*h+12,voidColor);
        DrawRectangle(x+i,y-h,4,2*h,blood);
        DrawRectangle(x+i,y-h,4,3,flesh);
        DrawRectangle(x+i,y-h+6,4,std::max(2,2*h-13),tarnish);
    }
    for (int side : {-1,1}) {
        for (int strand=0;strand<2;++strand) {
            for (int i=0;i<9;++i) {
                int a=x+side*(46+strand*20+(8-i)*(3-strand*3));
                int b=i*8+strand*2-3;
                int w=i%2 ? 4 : 10;
                DrawRectangle(a-w/2-2,b-2,w+4,15,voidColor);
                DrawRectangle(a-w/2,b,w,11,brass);
                if (w==10) DrawRectangle(a-3,b+3,6,5,voidColor);
                DrawRectangle(a-w/2,b,3,3,ivory);
            }
            int a=x+side*(46+strand*20);
            DrawRectangle(a-6,69,12,5,voidColor);
            DrawRectangle(a-3,68,6,3,brass);
        }
    }
    seal({float(x),float(y)},Color{36,15,26,255},brass,true);
    miniature(x,y);
}

void lid(int x,int y,float open,Vector2 gaze,float turn,float pupil,Color iris) {
    for (int i=-31;i<=31;i+=2) {
        int h=std::max(1,int((19-i*i/56.f)*open));
        int a=x+i-1;
        DrawRectangle(a,y-h-5,2,2*h+10,blood);
        DrawRectangle(a,y-h-3,2,2*h+6,voidColor);
        DrawRectangle(a,y-h,2,2*h,ivory);
        if (h>5) DrawRectangle(a,y-h+5,2,2*h-8,bone);
        for (int j=1-h;j<h;j+=2) {
            float dx=i-gaze.x, dy=j-gaze.y;
            float r=std::sqrt(dx*dx+dy*dy);
            if (r>16) continue;
            bool outer=r>10;
            float phase=std::atan2(dy,dx)+(outer ? turn : -turn);
            Color c=std::cos(phase*(outer ? 12 : 8))>0 ? iris : blood;
            if (r>14 || (r>9 && r<10)) c=voidColor;
            if (dx*dx/(pupil*pupil)+dy*dy/121<1) c=ink;
            if (std::abs(dx+4)<2 && std::abs(dy+5)<2) c=WHITE;
            DrawRectangle(a,y+j-1,2,2,c);
        }
    }
    // Stagger the two rows so the points interlock as the lids close.
    for (int side : {-1,1}) {
        for (int i=-27;i<=27;i+=6) {
            int h=std::max(1,int((19-i*i/56.f)*open));
            int length=std::min(h+1,4+int((1-open)*7));
            int a=x+i+side, b=y+side*h;
            DrawRectangle(a-3,b-(side>0 ? length-2 : 2),6,length,voidColor);
            DrawRectangle(a-2,b-(side>0 ? length-3 : 1),4,length-2,ivory);
            DrawRectangle(a-1,b-(side>0 ? length : 0),2,length,bone);
        }
    }
}
} // namespace

void hall() {
    // Continue the engraved rings into the paving joints.
    const auto& bounds=Layout::arena;
    BeginScissorMode(int(bounds.x),int(bounds.y),int(bounds.width),int(bounds.height));
    DrawRectangleRec(Layout::arena,Color{12,4,21,66});
    for (int i=0;i<96;++i) {
        float a=i*PI/48;
        auto point=[a](float r,float twist) {
            return Vector2{Layout::center.x+r*std::cos(a+twist),
                           Layout::center.y+r*std::sin(a+twist)};
        };
        Vector2 mid=point(200,0);
        DrawLineEx(point(70+i%5*16.f,-0.09f),mid,2,Color{24,8,20,91});
        DrawLineEx(mid,point(257+i%7*24.f,0.12f),2,Color{24,8,20,86});
        if (i%3==0) DrawLineEx(mid,point(274,0.06f),2,Color{129,61,60,95});
    }
    EndScissorMode();
    BeginMode2D({Layout::north,{Layout::center.x,92},0,Layout::arena.y/92.f});
    wallEye();
    EndMode2D();
}

void draw(const Boss& boss) {
    using State=Boss::State;
    using namespace Balance;
    bool resting=boss.state==State::AfterDash || boss.state==State::AfterBurst;
    bool burst=boss.state==State::WarnBurst;
    bool dash=boss.state==State::Dash;
    float progress=dash ? 1.f : 1-boss.timer/(resting ? bossRecovery : burst ? burstWarning : dashWarning);
    float opening=resting ? std::max(0.f,1-4*progress) : std::min(1.f,progress*5);
    float open=0.38f+0.62f*opening;
    Vector2 gaze{};
    if (dash || boss.state==State::WarnDash)
        gaze={boss.aim.x*11,boss.aim.y*7};
    Color rim=resting ? Color{53,111,112,255} : dash ? bone : ember;
    Vector2 p=boss.center;
    int x=int(std::round(p.x)),y=int(std::round(p.y));
    seal(p,boss.flash>0 ? WHITE : resting ? tarnish : fire,boss.flash>0 ? WHITE : rim);
    for (int side : {-1,1}) {
        for (int i=0;i<4;++i) {
            int a=x+side*(6+6*i);
            int b=y+24-i*2;
            int len=14-i*2-(i%2)*4;
            DrawRectangle(a-3,b,6,len,blood);
            DrawRectangle(a-1,b,2,len-2,flesh);
            DrawRectangle(a-2*side,b+len-2,2,4,brass);
        }
    }
    lid(x,y,open,gaze,opening*0.65f+progress*0.3f,burst ? 7-5*progress : 6,
        resting ? rim : dash ? bone : burst ? fire : ember);
}
}
