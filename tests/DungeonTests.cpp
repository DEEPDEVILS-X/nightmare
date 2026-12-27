#include "Dungeon.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <queue>
#include <set>
#include <stdexcept>
#include <utility>

namespace {
using namespace Dungeon;
using K = Kind;

// Hand-calculated coordinates and parent IDs, independent of direction parsing.
struct Expected {
    int x, y, parent;
    Kind kind;
};
const std::vector<Expected> expected[] = {
    {{1,0,0,K::Battle},{2,0,1,K::Battle},{2,1,2,K::Stairs},
     {1,-1,1,K::Chest},{2,-1,2,K::Shrine}},
    {{0,-1,0,K::Battle},{1,-1,1,K::Battle},{1,-2,2,K::Stairs},
     {-1,-1,1,K::Shrine},{2,-1,2,K::Chest}},
    {{1,0,0,K::Battle},{1,-1,1,K::Battle},{1,-2,2,K::Stairs},
     {1,1,1,K::Battle},{2,1,4,K::Chest},{2,-1,2,K::Shrine}},
    {{0,1,0,K::Battle},{1,1,1,K::Battle},{2,1,2,K::Stairs},
     {-1,1,1,K::Elite},{1,0,2,K::Shrine},{1,2,2,K::Chest}},
    {{1,0,0,K::Battle},{2,0,1,K::Battle},{2,-1,2,K::Battle},{3,-1,3,K::Boss},
     {1,-1,1,K::Battle},{1,-2,5,K::Shrine},{2,1,2,K::Chest}},
    {{-1,0,0,K::Battle},{-1,-1,1,K::Battle},{-1,-2,2,K::Battle},{0,-2,3,K::Stairs},
     {-1,1,1,K::Chest},{-2,-1,2,K::Elite},{-2,-2,3,K::Shrine}},
    {{0,-1,0,K::Battle},{1,-1,1,K::Battle},{1,-2,2,K::Battle},{1,-3,3,K::Stairs},
     {-1,-1,1,K::Battle},{-1,-2,5,K::Chest},{1,0,2,K::Battle},{2,0,7,K::Shrine}},
    {{1,0,0,K::Battle},{1,1,1,K::Battle},{1,2,2,K::Battle},{2,2,3,K::Stairs},
     {1,-1,1,K::Battle},{2,-1,5,K::Shrine},{0,2,3,K::Elite},{2,1,2,K::Chest}},
    {{1,0,0,K::Battle},{2,0,1,K::Battle},{2,-1,2,K::Battle},{2,-2,3,K::Battle},{1,-2,4,K::Stairs},
     {1,1,1,K::Battle},{2,1,6,K::Chest},{3,0,2,K::Battle},{3,-1,8,K::Shrine}},
    {{0,1,0,K::Battle},{-1,1,1,K::Battle},{-1,2,2,K::Battle},{-2,2,3,K::Battle},{-2,3,4,K::Boss},
     {1,1,1,K::Battle},{2,1,6,K::Shrine},{-2,1,2,K::Battle},{-3,1,8,K::Chest}}
};

void require(bool ok, const char* reason) {
    if (!ok) throw std::runtime_error(reason);
}

void verify(const Floor& floor, int n, Transform transform) {
    const auto& rooms = floor.rooms;
    const auto& reference = expected[n-1];
    const int count = static_cast<int>(rooms.size());
    require(floor.number == n && rooms.size() == reference.size()+1, "floor or room count");
    const Room& entry = rooms.at(0);
    require(entry.x == 0 && entry.y == 0 && entry.kind == K::Entrance, "entrance");
    std::set<std::pair<int,int>> positions;
    int doors = 0, elites = 0, bosses = 0;
    for (int i=0; i<count; ++i) {
        const Room& room = rooms[i];
        require(room.id == i && positions.emplace(room.x,room.y).second, "ID or overlap");
        if (i > 0) {
            auto [x,y,parent,kind] = reference[i-1];
            if (transform.mirror) x = -x;
            for (int turn=0; turn<transform.quarterTurns; ++turn) {
                int oldX = x;
                x = -y;
                y = oldX;
            }
            require(room.x == x && room.y == y && room.kind == kind, "coordinate or type");
            require(std::find(room.neighbors.begin(),room.neighbors.end(),parent) != room.neighbors.end(),
                    "missing template edge");
            if (kind == K::Stairs || kind == K::Boss) require(floor.exitId == i, "wrong endpoint");
        }
        if (room.kind == K::Elite) ++elites;
        if (room.kind == K::Boss) ++bosses;
        require(room.nextOnMainPath == (i < floor.exitId ? i+1 : noRoom), "main path marker");
        for (int d=0; d<4; ++d) {
            int id = room.neighbors[d];
            if (id == noRoom) continue;
            const Room& other = rooms.at(id);
            constexpr int dx[]{0,1,0,-1}, dy[]{-1,0,1,0};
            require(other.x-room.x == dx[d] && other.y-room.y == dy[d], "invalid door direction");
            require(other.neighbors[(d+2)%4] == i, "one-way door");
            ++doors;
        }
    }
    require(doors == 2*(count-1), "extra door");
    require(elites == int(n==4 || n==6 || n==8), "elite count");
    require(bosses == int(n==5 || n==10), "boss count");

    std::queue<int> pending;
    std::vector<int> distance(count,-1);
    distance[0] = 0;
    pending.push(0);
    while (!pending.empty()) {
        int id = pending.front();
        pending.pop();
        for (int next : rooms[id].neighbors) {
            if (next == noRoom || distance[next] >= 0) continue;
            distance[next] = distance[id]+1;
            pending.push(next);
        }
    }
    require(distance.at(floor.exitId) == floor.exitId, "exit unreachable or shortcut");
    require(std::find(distance.begin(),distance.end(),-1) == distance.end(), "unreachable room");
}

bool same(const Floor& a, const Floor& b) {
    if (a.number!=b.number || a.exitId!=b.exitId || a.rooms.size()!=b.rooms.size()) return false;
    for (int i=0; i<int(a.rooms.size()); ++i) {
        const auto& x=a.rooms[i];
        const auto& y=b.rooms[i];
        if (x.id!=y.id || x.x!=y.x || x.y!=y.y || x.kind!=y.kind ||
            x.neighbors!=y.neighbors || x.nextOnMainPath!=y.nextOnMainPath) return false;
    }
    return true;
}
}

int main() {
    using namespace Dungeon;
    int total=0, mainBattles=0, cases=0, failures=0;
    std::array<int,7> counts{};
    for (int n=1; n<=floorCount; ++n) {
        std::array<Floor,8> variants{};
        for (int v=0; v<8; ++v) {
            ++cases;
            try {
                Transform t{v%4,v>=4};
                variants[v]=generate(n,t);
                verify(variants[v],n,t);
            } catch (const std::exception& ex) {
                std::fprintf(stderr,"FAIL floor %d transform %d: %s\n",n,v,ex.what());
                ++failures;
            }
        }
        try {
            const auto fixed=generate(n);
            require(same(fixed,variants[0]),"fixed orientation");
            total+=int(fixed.rooms.size());
            mainBattles+=fixed.exitId-1;
            for (const auto& room:fixed.rooms) ++counts[int(room.kind)];
            if (n==4) {
                require(fixed.rooms.at(0).neighbor(Direction::East)==noRoom &&
                        fixed.rooms.at(5).neighbor(Direction::West)==noRoom,"false door 0-5");
            }
            std::set<int> seen;
            for (unsigned seed=0; seed<128; ++seed) {
                auto a=generateSeeded(n,seed);
                generateSeeded(n%floorCount+1,seed);
                require(same(a,generateSeeded(n,seed)),"seed reproducibility");
                auto it=std::find_if(variants.begin(),variants.end(),[&](const Floor& f){return same(a,f);});
                require(it!=variants.end(),"unknown transform");
                seen.insert(int(it-variants.begin()));
            }
            require(seen.size()==8,"seed coverage");
        } catch (const std::exception& ex) {
            std::fprintf(stderr,"FAIL floor %d: %s\n",n,ex.what());
            ++failures;
        }
    }
    if (total!=80 || mainBattles!=28 || counts!=std::array<int,7>{10,37,10,10,3,8,2}) {
        std::fprintf(stderr,"FAIL dungeon totals\n");
        ++failures;
    }
    std::printf("floors=%d rooms=%d transforms=%d failures=%d\n",floorCount,total,cases,failures);
    return failures ? 1 : 0;
}
