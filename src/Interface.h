#pragma once

struct Room;
namespace Art::UI {
void title(float open,int look);
void hud(const Room& game);
void overlay(const Room& game,float time,float open,int look);
}
