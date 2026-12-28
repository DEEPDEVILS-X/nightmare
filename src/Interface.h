#pragma once
#include "Dungeon.h"

struct Room;
namespace Art::UI {
void title(float open,int look);
void hud(const Room& game);
void doors(const Room& game,int look,float time,float eventTime);
void roomObject(Dungeon::Kind kind,bool claimed);
void overlay(const Room& game,float time,float open,int look);
}
