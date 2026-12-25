#pragma once

namespace Art::Shrine {
void load();
void unload();
void backdrop(int floor,float eventTime=0);
void rewardWalls(int floor,float time,bool leftFirst);
void doorway(float openness, int look, float time, float tears);
void exitGate();
void sigil(int x,int y,float open,int look,int scale);
void title(float open,int look);
void reflection(int x,int y,float time);
}
