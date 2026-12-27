#include "Minimap.h"
#include "PixelArt.h"

namespace Minimap {
namespace {
constexpr Color night{15,10,18,255}, brass{170,127,79,255}, dim{102,100,111,255};
constexpr Color lit{183,161,132,255}, teal{90,166,155,255}, danger{233,62,73,255};

void drawCell(const Cell& cell, float size) {
    const auto p=cell.position;
    Rectangle box{p.x-size/2,p.y-size/2,size,size};
    DrawRectangleRec(box,cell.visited ? Color{73,58,59,255} : night);
    DrawRectangleLinesEx(box,1,cell.visited ? lit : dim);
    if (!cell.icon) return;
    // Scale the original 15-unit symbols about each room's center.
    BeginMode2D({p,{0,0},0,size/15});
    constexpr int x=0, y=0;
    using Kind=Dungeon::Kind;
    switch (*cell.icon) {
    case Kind::Entrance:
        DrawRectangleLines(x-3,y-4,7,9,teal);
        break;
    case Kind::Battle:
        if (!cell.cleared) DrawPoly({0,0},4,4,0,brass);
        break;
    case Kind::Chest:
        DrawRectangle(x-4,y,9,4,brass);
        DrawRectangle(x-4,y-(cell.claimed ? 5 : 3),9,2,lit);
        if (!cell.claimed) DrawRectangle(x,y-1,2,3,night);
        break;
    case Kind::Shrine:
        DrawRectangle(x-4,y+3,9,1,lit);
        for (int i=-1;i<=1;++i) {
            int top=y-(i==0 ? 3 : 1);
            DrawRectangle(x+i*3,top,1,y+3-top,lit);
            if (!cell.claimed) DrawRectangle(x+i*3,top-2,2,2,brass);
        }
        break;
    case Kind::Elite:
        DrawRectangle(x-4,y,9,4,brass);
        for (int i=-1;i<=1;++i) DrawRectangle(x+4*i-1,y-4,2,5,brass);
        break;
    case Kind::Boss:
        DrawEllipse(x,y,5,3,lit);
        DrawRectangle(x-1,y-3,3,7,night);
        break;
    case Kind::Stairs:
        for (int i=0;i<3;++i) DrawRectangle(x-2-i,y-4+3*i,5+2*i,2,brass);
        break;
    }
    if (cell.cleared) {
        DrawLineEx({-4,0},{-1,3},2,teal);
        DrawLineEx({-1,3},{4,-3},2,teal);
    }
    EndMode2D();
}
}

void draw(const View& view) {
    BeginScissorMode(int(panel.x),int(panel.y),int(panel.width),int(panel.height));
    DrawRectangleRec(panel,night);
    DrawRectangleLinesEx(panel,2,brass);
    for (const auto& edge : view.passages) {
        auto a=view.cells[edge.from].position, b=view.cells[edge.to].position;
        DrawLineEx(a,b,2,dim);
        if (edge.locked) {
            float x=(a.x+b.x)/2, y=(a.y+b.y)/2;
            if (a.x==b.x) DrawRectangleRec({x-4,y-1,8,2},danger);
            else DrawRectangleRec({x-1,y-4,2,8},danger);
        }
    }
    for (const auto& cell : view.cells) drawCell(cell,view.size);
    DrawTriangle(view.tip,view.left,view.right,Art::mint);
    DrawLineEx(center,view.tip,1,Art::bone);
    EndScissorMode();
}
}
