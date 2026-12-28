#include "Minimap.h"
#include "Room.h"
#include <cmath>

namespace Minimap {
// Use the same step everywhere on this floor, even at the furthest wall.
static float floorStep(const Dungeon::Floor& floor) {
    int minX=0, maxX=0, minY=0, maxY=0;
    for (const auto& r : floor.rooms) {
        minX=std::min(minX,r.x);
        maxX=std::max(maxX,r.x);
        minY=std::min(minY,r.y);
        maxY=std::max(maxY,r.y);
    }
    const float reach = std::max(maxX-minX,maxY-minY) + .5f;
    const float space = std::min(panel.width,panel.height)/2 - margin;
    // Keep at least three pixels between rooms, including on wider floors.
    return std::min(defaultStep, (space+1.5f)/(reach+.5f));
}

View project(const Dungeon::Floor& floor, int currentId, Vector2 position, Vector2 facing, bool locked) {
    View view{};
    const auto& here = floor.rooms.at(currentId);
    const auto bounds = Balance::room;
    const float u = (position.x-bounds.x)/bounds.width;
    const float v = (position.y-bounds.y)/bounds.height;
    const float step = floorStep(floor);
    view.size = std::min(cellSize,step-3);
    view.cells.reserve(floor.rooms.size());
    view.passages.reserve(floor.rooms.size());
    for (const auto& r : floor.rooms) {
        Vector2 p{center.x + (r.x-here.x+.5f-u)*step,
                  center.y + (r.y-here.y+.5f-v)*step};
        Cell cell{p, r.visited, r.visited && r.cleared, r.visited && r.claimed, std::nullopt};
        if (r.visited || (r.kind==Dungeon::Kind::Elite &&
            std::find(here.neighbors.begin(),here.neighbors.end(),r.id)!=here.neighbors.end()))
            cell.icon = r.objectKind();
        if (r.kind==Dungeon::Kind::Boss && r.cleared && floor.number==5)
            cell.icon = Dungeon::Kind::Stairs;
        view.cells.push_back(cell);
        for (int next : r.neighbors) {
            if (next<=r.id) continue; // Skip missing doors and reverse copies.
            view.passages.push_back({r.id,next,locked && (r.id==currentId || next==currentId)});
        }
    }

    // The rear corners cancel the tip offset so the centroid stays fixed.
    view.tip = {center.x+7*facing.x, center.y+7*facing.y};
    Vector2 back{center.x-3.5f*facing.x, center.y-3.5f*facing.y};
    view.left = {back.x+4*facing.y, back.y-4*facing.x};
    view.right = {back.x-4*facing.y, back.y+4*facing.x};
    return view;
}

View build(const Room& game) {
    const auto& player = game.player;
    if (!game.exploring()) return {};
    return project(game.currentFloor(),game.currentRoom().id,player.position(),player.facing(),game.locked());
}
}
