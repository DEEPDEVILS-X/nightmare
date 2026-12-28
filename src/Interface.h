#pragma once
#include "Dungeon.h"

struct Room;
struct Menu;
namespace Art { struct Visuals; }
namespace Art::UI {
void title(float open,int look,const Menu& menu);
void hud(const Room& game);
void doors(const Room& game,int look,float time,float eventTime);
void roomObject(Dungeon::Kind kind,bool claimed);
void overlay(const Room& game,const Visuals& visuals,const Menu& menu);
}
