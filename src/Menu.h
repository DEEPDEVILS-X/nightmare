#pragma once
#include "Room.h"

enum class MenuAction { Move, Accept, Back, Settings, Title, Language, Previous, Next };
struct Menu {
    bool settings = false;
    bool confirming = false;
    int selected = 0;
    static constexpr std::size_t rows = 5;
    std::size_t page = 0;
    struct Passive { Upgrade id; int count; };
    static std::vector<Passive> passives(const RunStats& stats);
    static std::size_t equipmentPages(const Player& player);
    static std::size_t pages(const Player& player);
    Rectangle button(int row, Screen screen) const {
        float y = screen==Screen::Title ? 534.f : 396.f;
        return {450,y+row*68,380,54};
    }
    void act(Room& game, MenuAction action);
};
