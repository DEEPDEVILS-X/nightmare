#pragma once
#include "Room.h"

enum class MenuAction { Move, Accept, Back, Settings, Title, Language };
struct Menu {
    bool settings = false;
    bool confirming = false;
    int selected = 0;
    Rectangle button(int row, Screen screen) const {
        float y = screen==Screen::Title ? 534.f : 396.f;
        return {450,y+row*68,380,54};
    }
    void act(Room& game, MenuAction action);
};
