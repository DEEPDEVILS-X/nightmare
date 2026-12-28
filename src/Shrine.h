#pragma once

namespace Art {
enum class Theme { Gate, Pool, Nerves, Ribs, Eye };
}

namespace Art::Shrine {
void load();
void unload();
void backdrop(Theme theme,float eventTime=0);
void deepWalls(Theme theme);
void rewardWalls(Theme theme,float time,bool leftFirst);
void doorway(bool unlocked, int look, float time, float tears);
void exitGate(float opening);
void sigil(int x,int y,float open,int look,int scale);
void title(float open,int look);
void reflection(int x,int y,float time);
}
