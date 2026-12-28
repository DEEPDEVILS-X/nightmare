#include "Shrine.h"
#include "Hunter.h"
#include "Balance.h"
#include "Layout.h"
#include <algorithm>
#include <cmath>
#include <random>

namespace Art::Shrine {
namespace {
using namespace Balance;
constexpr int cx = int(Layout::center.x), cy = int(Layout::center.y);
constexpr int left = int(Layout::arena.x), top = int(Layout::arena.y);
constexpr int right = int(Layout::arena.x + Layout::arena.width), bottom = int(Layout::arena.y + Layout::arena.height);
constexpr int black = 0x100b13;
RenderTexture2D scenery{};
RenderTexture2D ribHall{};

Color rgb(int hex, int alpha = 255) {
    return {static_cast<unsigned char>(hex >> 16), static_cast<unsigned char>(hex >> 8),
            static_cast<unsigned char>(hex), static_cast<unsigned char>(alpha)};
}

void box(int x, int y, int w, int h, int color, int alpha = 255) {
    DrawRectangle(x,y,w,h,rgb(color,alpha));
}

// The carving is cut into the same two-pixel grid as the chips in the tiles.
void seal() {
    auto mark = [](int x, int y) {
        box(cx+x*2,cy+y*2+2,4,4,0x210f1a,115);
        box(cx+x*2,cy+y*2,4,4,0x875051,108);
    };
    auto oval = [&](int x, int a, int b, bool broken) {
        for (int i=0; i<720; ++i) {
            if (broken && ((i>58 && i<92) || (i>393 && i<401))) continue;
            float t=i*PI/360;
            mark(x+int(std::round(a*std::cos(t))),int(std::round(b*std::sin(t))));
        }
    };
    oval(0,142,88,true);
    oval(0,135,83,false);
    oval(0,100,61,true);
    oval(0,32,32,false);
    for (int side : {-1,1}) {
        oval(side*116,9,6,false);
        for (int i=0;i<104;++i) {
            mark(side*i, int(38*std::cos(i*PI/208)));
            mark(side*i,-int(38*std::cos(i*PI/208)));
            if (i>38 && i<99) mark(0,side*i);
            if (i<14) {
                mark(i/2,side*(98-i));
                mark(-i/2,side*(98-i));
            }
            if (i<25) box(cx-6+i/4,cy+side*i*2,14-i/2,2,0x20101a,145);
        }
    }
    for (int i=0;i<48;++i) {
        float t=i*PI/24;
        if (i>=4 && i<=6) continue;
        for (int j=0;j<(i%6==0 ? 15 : 4);++j)
            mark(int((127-j)*std::cos(t)),int((78-j)*std::sin(t)));
    }
}

void paving() {
    std::mt19937 grain(743);
    auto pick = [&](int n) { return int(grain()%n); };
    constexpr int shades[]{0x41242c,0x41232a,0x3c222a,0x392129,0x44272d,0x40242b};
    DrawRectangleRec(Layout::arena,rgb(0x23141e));
    for (int y=top,row=0;y<bottom;y+=56,++row) {
        for (int x=left-32*(row%2);x<right;x+=64) {
            box(x+2,y+2,62,54,shades[pick(6)]);
            box(x+2,y+2,2,34+pick(18),0x57353b,150);
            box(x+2,y+2,20+pick(42),2,0x674148,140);
            box(x+4,y+54,58,2,0x311921);
            for (int n=0;n<60;++n) {
                int px=x+2+2*pick(27), py=y+2+2*pick(24);
                box(px,py,2+2*pick(5),2+2*pick(3),pick(2)?0x9a6460:0x100913,6+pick(20));
            }
            if (pick(4)==0) {
                int px=x+10+pick(34);
                for (int i=0;i<4+pick(9);++i) {
                    px+=pick(2)*4-2;
                    box(px,y+2*i,4,2,0x27161c);
                    box(px+4,y+2*i,2,2,0x653942);
                }
            }
            if (pick(5)==0)
                for (int i=0;i<4;++i) box(x+2,y+2+i*2,10-i*2,2,0x24151e);
        }
    }
    seal();
    // Shallow, broken stains concentrated around mortar joints near the walls.
    for (int n=0;n<23;++n) {
        int x=left+pick(int(Layout::arena.width)), y=top+56*(pick(9)+1);
        if (std::abs(x-cx)<365 && std::abs(y-cy)<208) continue;
        for (int i=0;i<52;++i) {
            int dx=pick(40)-pick(40), dy=pick(13)-pick(13);
            box(x+dx,y+dy,4+pick(14),2+pick(4),0x400817,155);
            if (pick(8)==0) box(x+dx,y+dy,4,2,0x973947,135);
        }
    }
    for (int i=0;i<14;i++) {
        float d=i*4.f;
        DrawRectangleLinesEx({Layout::arena.x+d,Layout::arena.y+d,Layout::arena.width-2*d,Layout::arena.height-2*d},
                             4,rgb(black,155-i*11));
    }
}

void stoneBlock(int x,int y,int w,int h) {
    box(x,y,w,h,black);
    box(x+2,y+2,w-4,h-5,0x352935);
    box(x+3,y+3,w-7,2,0x68505a);
    box(x+4,y+5,3,h-9,0x483843);
    box(x+w-7,y+5,5,h-8,0x231922);
    box(x+9,y+3,w/4,2,0x896969);
    box(x+w*2/3,y+2,4,4,0x251925);
}

void candles(int x,int y) {
    DrawCircleGradient(x,y-15,76,rgb(0xff7726,77),rgb(0xd34013,0));
    for (int i=-1;i<=1;++i) {
        int a=x+i*11, b=y-(i==0?21:i<0?10:14);
        box(a-4,b,8,y-b,0x8b4832);
        box(a-3,b,4,y-b-2,0xe8984b);
        box(a-4,b,8,3,0xffcf71);
        box(a+2,b,2,6,0xffb85d);
        box(a-3,b-9,6,7,0xf67422);
        box(a-1,b-13,3,10,0xffac32);
        box(a-1,b-7,3,4,0xffdf74);
        DrawCircleGradient(a,b-6,19,rgb(0xff9921,66),rgb(0xff7711,0));
    }
}

void band(int x,int y) {
    for (int i=-3;i<=3;++i)
        stoneBlock(x+i*10-6,y-i*i/2,14,22);
    for (int i=-3;i<=3;++i) {
        int a=x+i*10-5, b=y-i*i/2;
        box(a,b,10,4,0x53404a);
        box(a,b+16,10,4,0x211720);
        box(a,b+16,7,1,0x886360);
    }
    for (int r : {11,8,4})
        DrawPoly({float(x),float(y+10)},4,float(r),0,rgb(r==11?black:r==8?0x755052:0x2e161f));
}

// Twisting strands pass behind one another. A squeezed face fills the split.
void column(int x,int y,int phase) {
    box(x-27,y,54,200,black);
    for (int strand=0;strand<4;++strand) {
        for (int i=12;i<190;i+=2) {
            double t=i*.056+phase+strand*1.6;
            int a=x+int(16*std::sin(t)), b=y+i;
            int r=6+int(3*std::cos(t*2.3))+strand%3;
            box(a-r-2,b,2*r+4,2,0x240d19);
            box(a-r,b,2*r,2,0x570f24);
            box(a-r+2,b,r+2,2,0x8d2437);
            box(a-r+3,b,r/2,2,0xbc4550);
            if (std::sin(t*4)>0.72) box(a-r+3,b,2,2,0xf88c82);
        }
    }
    int a=x+(x<cx?6:-6), b=y+68+phase*3;
    for (int j=-14;j<=14;j+=2) {
        int r=12-j*j/24-std::max(j,0)/5;
        box(a-r-2,b+j,2*r+4,2,0x470f20);
        box(a-r,b+j,2*r,2,0x983747);
        box(a-r+2,b+j,r,2,0xc26360);
    }
    for (int s : {-1,1}) {
        box(a+s*6-3,b-5,6,4,0x310e1c);
        box(a+s*6-3,b-7,6,2,0xe58072);
        box(a+s*6-2,b-2,2,6,0x671023);
        box(a+s*6,b-4,2,1,0xf89882);
        box(a+s*10-2,b+3,4,3,0x510719);
    }
    box(a-2,b-3,3,6,0xe98571);
    box(a-13,b+5,26,3,0x360e1b);
    box(a-7,b+8,13,2,0xce625b);
    for (int dy : {0,102,184}) band(x,y+dy);
    stoneBlock(x-35,y-12,70,16);
    stoneBlock(x-36,y+201,72,18);
}

float ramp(float t,float start,float duration) {
    float u=std::clamp((t-start)/duration,0.f,1.f);
    return u*u*(3-2*u);
}

void tearsAtDoor(float t) {
    // The wax runs down even when the blood reverses.
    for (int side : {-1,1})
        box(cx+side*304+2,top-41,2,6+int(12*ramp(t,2,2.4f)),0xffbd6e);
    float fall=ramp(t,2,.48f);
    float rise=ramp(t,2.98f,1.3f);
    if (rise>=1) return;
    int length=int((8+19*fall)*(1-rise));
    box(cx-2,top-34,5,length,0x93122e);
    box(cx,top-34,2,length,0xde3740);
    for (int i=0;i<3;++i) {
        float u=ramp(t,2.98f+.31f*i,.68f);
        if (u>=1) continue;
        int x=cx+int((i-1)*6*fall*(1-u)+40*u);
        int y=top-34+int((21+i*2)*fall*(1-u)-12*u*u);
        box(x-4,y-3,8,6,0x560d21);
        box(x-3,y-4,6,8,0xc51a32);
        box(x,y-2,2,3,0xff7161);
    }
}

// The exit extends the same lintel downwards to reveal the teeth.
void portal(int base, bool cleared, float open, int look, float time, float tears=-1) {
    const int cx=cleared ? width/2 : int(Layout::center.x);
    int sill=base+(cleared?216:72);
    int eyeY=base+43;
    box(cx-62,base+27,124,sill-base-27,black);
    for (int s : {-1,1}) {
        for (int i=0;i<6;++i) {
            int x=cx+s*(6+i*10)-5, y=base+9+i*i;
            box(x,y,10,sill-y,0x250f1a);
            box(x+1,y,8,sill-y,0x56202b);
            box(x+2,y,2,sill-y,0x78313b);
            for (int j=0;j<5;++j) box(x+5,y+4+j*7,2,4,0x411522);
        }
        for (int y=base+38;y<sill;y+=24)
            stoneBlock(cx+s*68-12,y,24,std::min(26,sill-y+6));
        for (int i=0;i<7;++i)
            stoneBlock(cx+s*(65-i*10)-9,base+2+(6-i)*(6-i),18,20);
    }
    stoneBlock(cx-10,base,20,24);
    DrawPoly({float(cx),float(base+11)},4,5,0,rgb(0xa93c46));
    for (int i=0;i<3;++i)
        stoneBlock(cx-70-i*8,sill+i*5,140+i*16,10);
    sigil(cx,eyeY,open,look,1);
    if (!cleared && tears>=0) {
        tearsAtDoor(tears);
    } else if (!cleared && open>0) {
        int drop=int(std::fmod(time*20,23.f));
        box(cx-2,eyeY+14,4,10+drop/3,0xa80b23);
        box(cx,eyeY+15,1,8,0xff4b41);
        box(cx-2,eyeY+17+drop,4,6,0xea2430);
        box(cx-5,sill+5,12,2,0x961224);
    }
    if (!cleared) return;

    // The two jaws part together. At full opening the original contour is unchanged.
    auto jawWidth = [open](int j) {
        return 6 + int(34*open*std::sin(PI*j/142));
    };
    // Curved gum line, with each tip turning back into the dark opening.
    for (int j=0;j<142;++j) {
        int w=jawWidth(j);
        int y=base+73+j;
        box(cx-w,y,2*w,1,0x09060e);
        for (int s : {-1,1}) {
            int x=cx+s*w;
            box(x-7,y,15,1,0x581126);
            box(x-4,y,8,1,0xa03140);
            box(x-2,y,3,1,0xe25e5b);
        }
    }
    for (int s : {-1,1}) {
        for (int i=0;i<9;++i) {
            int j=12+15*i;
            int x=cx+s*jawWidth(j);
            int y=base+73+j;
            int length=std::min(jawWidth(j),9+int(10*std::sin(PI*j/142))+i%3*2);
            for (int d=0;d<length;++d) {
                int h=1+11*(length-d)/length;
                int bend=d*d*10/(length*length);
                int a=x-s*d, b=y-h/2+bend;
                box(a,b-1,1,h+2,0x451824);
                box(a,b,1,h,d<4?0x96504b:0xc38c72);
                box(a,b,1,std::max(1,h/2),d<4?0xd98669:0xffdbab);
            }
        }
        stoneBlock(cx+s*103-22,sill-3,44,18);
        candles(cx+s*103,sill-3);
    }
}

// A single side-wall insert per floor. Keep the full playable rectangle free.
void pool(int x,int y,bool sword,float time) {
    stoneBlock(x-30,y-64,60,129);
    box(x-24,y-56,48,109,0x300a18);
    for (int i=0;i<33;++i)
        box(x-22+(19*i)%34,y-48+(i*37)%94,4+i%8,2,i%3?0x661225:0x9c283a);
    for (int i=-2;i<=2;++i) {
        int h=12+(i+2)%3*6;
        box(x+i*10-2,y-56,4,h,black);
        box(x+i*10-2,y-54,1,h-3,0x957175);
    }
    float sink=ramp(time,0,.74f);
    if (sword) {
        int rise=int(27*ramp(time,.1f,.8f));
        box(x-23,y+20-rise,46,32+rise,0x531021);
        box(x-22,y+20-rise,44,2,0x9d3140);
        y-=rise;
    }
    DrawEllipse(x,y+21,21,6,rgb(0x86192b));
    DrawEllipse(x,y+20,19,5,rgb(0x270919));
    if (sword) {
        // The grip exists only below the surface.
        for (int i=0;i<15;++i) {
            int a=x-6+i,b=y+16-2*i;
            box(a-4,b,8,2,black);
            box(a-2,b,4,2,0x64b4b0);
            box(a-2,b,2,2,0xd3e4cd);
        }
        for (int i=0;i<10;++i) box(x-16+i*2,y+11+i,3,3,0xe5a453);
        float grip=ramp(time,.36f,.64f);
        box(x-10,y+20,7,24,0x77333a);
        for (int i=0;i<4;++i) {
            int a=x-13+i, b=y+24+i*5;
            int len=10+int((1-grip)*(12-i));
            box(a,b,len,4,0xab6360);
            box(a+1,b,5,2,0xe6a780);
            box(a+len-3,b+int(grip*2),4,3,0xd18970);
        }
        box(x-22,y+22,19,2,0xef6c65);
        box(x+4,y+19,11,2,0xffafa1);
    } else {
        for (int i=0;i<22-int(22*sink);++i) {
            int a=x-int(10*std::sin(i*.21)),r=8-i/3;
            box(a-r-2,y+20-i*2,2*r+4,2,black);
            box(a-r,y+20-i*2,2*r,2,0x95263d);
            if (i%4) box(a-r+2,y+20-i*2,2,2,0xf78e81);
        }
    }
}

void niche(int x,int y) {
    stoneBlock(x-30,y-43,60,94);
    DrawCircle(x,y-11,23,rgb(black));
    box(x-23,y-11,46,44,black);
    for (int i : {-1,1,0}) {
        int a=x+i*13,b=y+std::abs(i)*21-7;
        DrawPoly({float(a),float(b)},8,12,0,rgb(0x674047));
        DrawPoly({float(a),float(b-2)},8,10,0,rgb(0xc49176));
        box(a-6,b+5,12,7,0xb88771);
        for (int s : {-1,1}) box(a+s*5-3,b-3,6,6,black);
        box(a-1,b+2,3,3,black);
        for (int j=-1;j<=1;++j) box(a+j*4,b+8,1,4,black);
    }
    stoneBlock(x-28,y+30,56,13);
}

void severedFace(int x,int side,int y=170,int swallow=0) {
    // The flat edges meet when the two halves are put together.
    int cut=x-side*18;
    for (int j=-30;j<=30;j+=2) {
        int w=30-j*j/44-std::max(j,0)/5;
        int a=side<0?cut-w:cut;
        box(a-2,y+j,w+4,2,0x430d20);
        box(a,y+j,w,2,0xc57569);
        box(a+(side<0?0:w-4),y+j,4,2,0x923648);
    }
    int eye=cut+side*13;
    DrawEllipse(eye,y-5,10,8,rgb(0x471121));
    DrawEllipse(eye,y-5,7,4,rgb(0xe5ad8a));
    box(eye-side*3-2,y-9,4,8,black);
    box(eye-3,y+1,3,12,0x8d1c32);
    box(cut+(side<0?-17:0),y+15-swallow/2,17,5+swallow,0x451221);
    for (int i=0;i<3;++i) box(cut+side*(3+i*5)-2,y+15-swallow/2,4,3,0xe9ac89);
}

void nervePassage(int x,int side,float t) {
    column(x,265,side);
    float emerge=ramp(t,1.12f,.62f);
    float pulse=side<0 ? ramp(t,.22f,.23f)-ramp(t,.78f,.23f)
                       : ramp(t,1,.3f)-ramp(t,1.65f,.36f);
    int y=side<0 ? 310+int(108*ramp(t,.28f,.73f)) : 411-int(53*emerge);
    int radius=int(23*pulse);
    if (radius>0) {
        DrawEllipse(x,y,radius+4,radius+6,rgb(0x420d20));
        DrawEllipse(x,y,radius,radius+3,rgb(0x992336));
        DrawEllipse(x-3,y-3,radius*.68f,radius*.8f,rgb(0xcd5256));
        box(x-6,y-7,5,3,0xef9a73);
    }
    if (side>0 && emerge>0) {
        int jaw=int(10*(ramp(t,1.69f,.22f)-ramp(t,1.93f,.24f)));
        int throat=int(25*ramp(t,2.03f,.36f));
        if (throat>0 && throat<25)
            DrawEllipse(x-9,366+throat,9,8,rgb(0xd58373));
        BeginScissorMode(x-33,284,66,110);
        severedFace(x,side,420-int(81*emerge),jaw);
        EndScissorMode();
    }
    band(x,395);
    box(x-21,416,42,5,black);
}

void turnHood(int x,int y,int side,int row,int order,float time) {
    float local=time-.3f-order*.39f;
    int frame=local<0 ? 0 : local<.19f ? 1 : 2;
    DrawEllipse(x,y,24,22,rgb(black));
    int tilt=(row==0 ? 1 : -1)*frame*2;
    if (frame==1) {
        for (int i=-15;i<17;++i) {
            int w=17-i*i/24;
            box(x-w,y+i,w*2,1,0x50465d);
            if (i>-8) box(x-w+4,y+i,2*w-8,1,black);
        }
    } else {
        carvedHood(x,y,frame==0 ? side : -side);
    }
    if (frame!=2) return;
    int a=x-side*6,b=y+tilt;
    DrawEllipse(a,b,12,9,rgb(black));
    if (order==3) {
        for (int i=-3;i<=3;++i) {
            box(a+3*i-1,b-3,2,7,0xe5c6a1);
            box(a+3*i-1,b,2,1,0x916458);
        }
    } else {
        DrawEllipse(a,b,7,4,rgb(0xb17c6a));
        box(a-side*3-2,b-3,4,7,black);
    }
}

void nerve(int x,int side) {
    severedFace(x,side);
    for (int i=0;i<12;++i)
        box(x+i%3*4-6,201+i*2,7,3,black);
    for (int y : {251,460}) {
        DrawEllipse(x,y,26,21,rgb(0x792439));
        DrawEllipse(x,y,22,17,rgb(black));
    }
    for (int i=0;i<105;++i) {
        int y=251+2*i, a=x+int(13*std::sin(i*.105+side));
        for (int j : {-1,1}) {
            int u=a+j*int(6*std::cos(i*.22));
            box(u-8,y,16,2,0x330b1d);
            box(u-6,y,12,2,0x972039);
            box(u-4,y,5,2,0xd84a54);
            if (i%7<3) box(u-4,y,2,2,0xffab86);
        }
    }
}

void ribs(int x,int side,bool facingOut) {
    for (int i=0;i<6;++i) {
        int y=232+40*i;
        for (int layer=0;layer<3;++layer) {
            for (int j=0;j<29;++j) {
                int a=x+side*(19-j*3/2), b=y+int(42-42*std::cos(j*.052));
                int r=7-j/5;
                if (layer==0) box(a-2,b-r-2,5,2*r+4,black);
                if (layer==1) box(a-1,b-r,3,2*r,0x96605c);
                if (layer==2) box(a-1,b-r,3,r,0xe0af8c);
            }
        }
    }
    for (int i=0;i<2;++i) {
        int y=i==0?top+10:bottom-222;
        int b=y+68+(2*i+side)*3;
        DrawEllipse(x,b,19,17,rgb(black));
        carvedHood(x,b,facingOut ? side : -side);
    }
    stoneBlock(x-24,cy+10,48,18);
    candles(x,cy+10);
    for (int i=-5;i<=5;++i)
        for (int j=0;j<4;++j)
            box(x+i*4-2+j/2,cy+15+j*2,4-j,2,0xeac098);
}

void sideWalls(Theme theme,float eventTime) {
    for (int side : {-1,1}) {
        int x=Layout::wallX(side);
        BeginScissorMode(x-Layout::trim/2,top,Layout::trim,int(Layout::arena.height));
        box(x-30,225,60,255,black);
        if (theme==Theme::Pool) {
            if (side<0) {
                pool(x,cy-144,false,eventTime);
                pool(x,cy+144,true,eventTime);
                stoneBlock(x-30,cy-72,60,24);
                candles(x,cy-72);
            } else {
                for (int y : {cy-188,cy-96,cy+112}) niche(x,y);
            }
        } else if (theme==Theme::Nerves) {
            nerve(x,side);
        } else if (theme==Theme::Ribs || theme==Theme::Eye) {
            ribs(x,side,theme==Theme::Ribs);
        }
        EndScissorMode();
    }
}

void paint() {
    ClearBackground(rgb(black));
    for (int y=0;y<height;y+=24)
        for (int x=-32*(y/24%2);x<width;x+=64)
            stoneBlock(x,y,64,25);
    box(0,0,width,height,black,173);
    BeginScissorMode(left,top,int(Layout::arena.width),int(Layout::arena.height));
    paving();
    EndScissorMode();
    for (int x=left;x<right;) {
        int span=right-x<56 ? right-x : 40;
        stoneBlock(x,top-15,span,15);
        stoneBlock(x,bottom,span,15);
        x+=span;
    }
    for (int side : {-1,1}) {
        int x=Layout::wallX(side);
        BeginScissorMode(x-Layout::trim/2,top,Layout::trim,int(Layout::arena.height));
        for (int i=0;i<2;++i) {
            int y=i==0?top+10:bottom-222;
            column(x,y,2*i+side);
            candles(x,y+200);
        }
        EndScissorMode();
        int a=cx+side*304;
        stoneBlock(a-24,top-21,48,20);
        candles(a,top-21);
        for (int i=0;i<6;++i)
            box(a-16+i%3*8,top+4+i*5,27-i*3,2,0xf48235,50-i*7);
    }
}
} // namespace

void load() {
    scenery=LoadRenderTexture(width,height);
    if (!IsRenderTextureValid(scenery)) return;
    BeginTextureMode(scenery);
    paint();
    EndTextureMode();
    // Only the four faces change, and only after the battle.
    ribHall=LoadRenderTexture(width,height);
    if (IsRenderTextureValid(ribHall)) {
        BeginTextureMode(ribHall);
        paint();
        sideWalls(Theme::Ribs,0);
        EndTextureMode();
    }
}

void unload() {
    if (IsRenderTextureValid(ribHall)) UnloadRenderTexture(ribHall);
    if (IsRenderTextureValid(scenery)) UnloadRenderTexture(scenery);
}

void rewardWalls(Theme theme,float time,bool leftFirst) {
    for (int side : {-1,1}) {
        if (theme==Theme::Nerves) {
            nervePassage(Layout::wallX(side)-side*4,side,time);
        } else if (theme==Theme::Ribs) {
            int first=(side<0)==leftFirst ? 0 : 2;
            for (int i=0;i<2;++i) {
                int y=(i==0 ? top+10 : bottom-222)+68+(2*i+side)*3;
                turnHood(Layout::wallX(side),y,side,i,first+i,time);
            }
        }
    }
}

void backdrop(Theme theme,float eventTime) {
    if (theme==Theme::Ribs && IsRenderTextureValid(ribHall)) {
        DrawTextureRec(ribHall.texture,{0,0,float(width),-float(height)},{0,0},WHITE);
    } else {
        if (IsRenderTextureValid(scenery))
            DrawTextureRec(scenery.texture,{0,0,float(width),-float(height)},{0,0},WHITE);
        else paint();
        if (theme!=Theme::Gate) sideWalls(theme,eventTime);
    }
    // Connected doors are drawn over these stone slots.
    for (Rectangle slot : Layout::doorSlots) {
        int rows=slot.height>slot.width ? 4 : 1;
        int h=int(slot.height)/rows;
        for (int i=0;i<rows;++i)
            stoneBlock(int(slot.x),int(slot.y)+i*h,int(slot.width),h);
    }
}

// The second descent reuses the masonry. Tint only the scenery, before combat
// and the HUD, and keep the center of each wall clear for actual doors.
void deepWalls(Theme theme) {
    Color shade{};
    int accent=0;
    switch (theme) {
    case Theme::Pool:   shade={5,64,83,48};  accent=0x52b5b1; break;
    case Theme::Nerves: shade={76,23,85,45}; accent=0xd47796; break;
    case Theme::Ribs:   shade={92,13,28,43}; accent=0xe8b17d; break;
    case Theme::Gate:   shade={8,56,51,53};  accent=0x71c099; break;
    case Theme::Eye:    shade={19,7,47,70};  accent=0xb492d7; break;
    }
    DrawRectangle(0,0,width,height,shade);
    for (int side : {-1,1}) {
        int x=cx+side*254;
        for (int i=-2;i<=2;++i) {
            int h=12-4*std::abs(i);
            box(x+i*18-2,top-13-h,5,h,accent);
            box(x+i*18-1,top-13-h,2,h,black);
        }
        if (theme==Theme::Eye || theme==Theme::Gate)
            sigil(x,top-46,theme==Theme::Eye ? 1.f : .45f,-side*3,1);
        else if (theme==Theme::Pool)
            for (int i=-1;i<=1;++i) DrawEllipse(x+i*16,top-36-9*std::abs(i),3,6,rgb(accent));
        else if (theme==Theme::Nerves)
            for (int i=-1;i<=1;++i) {
                box(x+i*14-2,top-49,4,20,accent);
                DrawCircle(x+i*14,top-49,5,rgb(0x9f345f));
            }
        else carvedHood(x,top-44,side);
    }
}

void doorway(bool unlocked, int look, float time, float tears) {
    BeginMode2D({Layout::north,Layout::north,0,top/92.f});
    portal(top-92,false,unlocked ? 1.f : 0.f,look,time,tears);
    if (!unlocked) {
        for (int sign : {-1,1}) for (int i=-7;i<=7;++i) {
            int x=cx+i*8, y=top-24+sign*i*2;
            DrawEllipse(x,y,6,4,rgb(0xb49166));
            DrawEllipse(x,y,4,2,rgb(black));
        }
    } else {
        box(cx-35,top-26,70,26,black);
        for (int i=0;i<3;++i) box(cx-28-i*5,top-19+i*7,56+i*10,3,0x98674e);
    }
    EndMode2D();
}

void exitGate(float opening) {
    portal(240,true,opening,0,0);
}

void sigil(int centerX,int centerY,float open,int look,int scale) {
    auto pixel=[=](int x,int y,int w,int h,int color) {
        box(centerX+x*scale,centerY+y*scale,w*scale,h*scale,color);
    };
    for (int i=-22;i<=22;++i) {
        int h=15-i*i*15/484;
        int y=int((1-open)*h*.54f), r=int(open*h);
        int x=i*2;
        pixel(x,y-r-6,2,r*2+11,0x2d0c19);
        pixel(x,y-r-5,2,3,0xb23f4c);
        pixel(x,y+r+2,2,2,0x8a2736);
        if (r==0) continue;
        pixel(x,y-r,2,r*2,0xb93942);
        pixel(x,y-r+2,2,std::max(0,2*r-5),0xe2695a);
        int d=std::abs(i-look);
        if (scale>1 && r>5) {
            pixel(x,y-r+3,2,r-4,0xee8367);
            if (std::abs(i)%5==1) pixel(x,y+r-5,1,4,0xc24647);
            if (d==7) pixel(x,y-r,2,r*2,0x751829);
        }
        if (d<7) pixel(x,y-r,2,2*r,0x9c152b);
        if (scale>1 && d<7 && r>9)
            pixel(x,y-r+2,2,3+d%3,0xcb3541);
        if (d<3) pixel(x,y-r+d*2,2,std::max(0,2*r-d*4),black);
        if (d==3 && i<look && r>8) pixel(x,y-7,3,4,0xffd59a);
    }
}

void title(float open,int look) {
    constexpr int cx=width/2;
    backdrop(Theme::Gate);
    box(0,0,width,height,black,212);
    DrawCircleGradient(cx,230,460,rgb(0x992039,120),rgb(black,0));
    for (int side : {-1,1}) {
        for (int i=0;i<4;++i) column(cx+side*472,192*i-32,i);
        for (int i=0;i<15;++i) {
            int x=cx+side*(258-i*18);
            int y=34+(14-i)*(14-i);
            stoneBlock(x-24,y,48,44);
            box(x-9,y+40,18,3,0x916142);
        }
        for (int i=0;i<4;++i) stoneBlock(cx+side*262-24,250+34*i,48,36);
        for (int i=0;i<31;++i) {
            int x=cx+side*(402-7*i), y=10*i-6-i*i/12;
            int w=i%2 ? 8 : 16;
            box(x-w/2-2,y-2,w+4,20,black);
            box(x-w/2,y,w,16,0x915941);
            box(x-w/2,y,4,6,0xe5ad74);
            if (w==16) box(x-4,y+3,8,10,black);
        }
        for (int i=0;i<3;++i) {
            int x=cx+side*(210+60*i), y=370-i%2*34;
            if (i==1) stoneBlock(x-30,y+30,60,34);
            stoneBlock(x-30,y,60,30);
            candles(x,y);
        }
        for (int i=0;i<9;++i) {
            int x=cx+side*(30+17*i);
            int y=229+60-i*i/2;
            box(x-2,y,4,36-i*3,0x72172c);
            box(x,y,2,21-i*2,0xbe3840);
        }
    }
    for (int i=0;i<3;++i) stoneBlock(cx-216-i*16,368+i*10,432+i*32,14);
    for (int i=0;i<36;++i) {
        float a=i*PI/18;
        DrawRing({float(cx),219},151,153,i*10.f,i*10.f+8,4,rgb(0x986043));
        DrawPoly({cx+162*std::cos(a),219+162*std::sin(a)},4,i%3 ? 3.f : 6.f,0,rgb(0xc7905a));
    }
    sigil(cx,219,open,look,4);
    if (open>0.5f) {
        box(cx-3,279,6,54,0xa11229);
        box(cx,283,2,37,0xe53936);
        box(cx-3,343,6,9,0xe53936);
    }
}

// A separate miniature stays alive after the defeated enemies are released.
void reflection(int x,int y,float time) {
    DrawCircleGradient(x,y,96,rgb(0x98172b,138),rgb(black,0));
    for (int s : {-1,1}) {
        for (int i=0;i<5;++i)
            stoneBlock(x+s*(46-10*i)-8,y-78+(4-i)*(4-i)*2,18,18);
        for (int i=0;i<5;++i) stoneBlock(x+s*46-8,y-32+i*16,18,18);
        if (time<2.1f) candles(x+s*60,y+45);
    }
    for (int i=0;i<4;++i) stoneBlock(x-56-i*6,y+45+i*8,112+i*12,13);
    float walk=ramp(time,.36f,1.68f);
    float bite=ramp(time,2.06f,.68f);
    int a=x-29+int(29*walk);
    int step=walk>0 && walk<1 ? int(5*std::sin(walk*PI*6)) : 0;
    int b=y+22-int(44*walk)-std::abs(step)/2;
    DrawEllipse(x,y-15,36,48,rgb(black));
    DrawEllipse(a,b+23,15,3,rgb(0x361222));
    for (int s : {-1,1}) {
        box(a+s*step-2,b+9,5,11,0x506580);
        box(a+s*step-2,b+18,7,4,0x8497a8);
    }
    for (int i=0;i<12;++i) {
        int w=5+i/2;
        box(a-w,b-8+i*2,2*w,2,0x263247);
        box(a-w,b-8+i*2,3,2,0x657f93);
    }
    box(a-5,b-6,13,9,black);
    box(a+3,b-4,3,3,0x42ffda);
    box(a+9,b+7,17,2,0xbfe7df);
    box(a+11,b+4,2,8,0xd29a63);
    for (int i=-5;i<=5;++i) {
        int h=43-i*i;
        int length=6+int((h-5)*bite);
        for (int s : {-1,1}) {
            int root=y-15+s*h;
            int gum=std::max(3,length-12);
            for (int j=0;j<length;++j) {
                int w=j<gum ? 7 : 1+6*(length-j)/(length-gum);
                int color=j<gum-3 ? 0x72142b : j<gum ? 0xb8424b :
                          j<gum+3 ? 0xc38873 : 0xf1c797;
                box(x+6*i-w/2,root-s*j,w,1,color);
            }
        }
    }
    if (time>=2.8f) {
        float light=ramp(time,2.8f,.64f);
        sigil(x,y-15,light,0,1);
        for (int side : {-1,1}) {
            int wick=x+side*16;
            box(wick-2,y-16,4,10,0x8a4328);
            DrawCircleGradient(wick,y-20,18,rgb(0xff872a,int(140*light)),rgb(black,0));
            box(wick-2,y-15-int(8*light),4,int(8*light),0xffb64b);
            box(wick-1,y-19,2,4,0xffdf8c);
        }
    }
}
}
