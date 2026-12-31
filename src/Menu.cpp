#include "Menu.h"
#include "Language.h"

std::vector<Menu::Passive> Menu::passives(const RunStats& s) {
    std::vector<Passive> result;
    auto add=[&](Upgrade id,int count) {
        if (count>0) result.push_back({id,count});
    };
    for (std::size_t i=0;i<s.stacks.size();++i)
        add(Balance::blessings[i].id,s.stacks[i]);
    add(Upgrade::Whetstone,s.whetstones);
    add(Upgrade::Crystal,s.crystals);
    add(Upgrade::Frenzy,s.frenzyRooms);
    add(Upgrade::Contract,s.contract);
    add(Upgrade::Sacrifice,s.sacrifice);
    return result;
}

std::size_t Menu::equipmentPages(const Player& player) {
    auto count=std::max(player.collection(false).size(),player.collection(true).size());
    return (count+rows-1)/rows;
}

std::size_t Menu::pages(const Player& player) {
    return equipmentPages(player)+(passives(player.attributes()).size()+rows-1)/rows;
}

void Menu::act(Room& game, MenuAction action) {
    const bool title = game.screen==Screen::Title;
    if (!title && game.screen!=Screen::Paused) return;
    if (action==MenuAction::Previous || action==MenuAction::Next) {
        if (!title && !confirming) {
            auto count=pages(game.player);
            page=(page+(action==MenuAction::Next ? 1 : count-1))%count;
        }
        return;
    }
    if (action==MenuAction::Move) {
        selected = 1-selected;
        return;
    }
    if (title && settings) {
        if (action==MenuAction::Language || (action==MenuAction::Accept && selected==0))
            Language::toggle();
        else if (action==MenuAction::Back || action==MenuAction::Accept) {
            settings=false;
            selected=0;
        }
    } else if (title) {
        if (action==MenuAction::Settings || (action==MenuAction::Accept && selected==1)) {
            settings=true;
            selected=0;
        } else if (action==MenuAction::Accept) game.start();
    } else if (confirming) {
        if (action==MenuAction::Accept || action==MenuAction::Back) {
            if (action==MenuAction::Accept && selected==0) { page=0; game.returnToTitle(); }
            confirming=false;
            selected=0;
        }
    } else if (action==MenuAction::Title || (action==MenuAction::Accept && selected==1)) {
        confirming=true;
        selected=1; // Default to No.
    } else if (action==MenuAction::Back || action==MenuAction::Accept) {
        selected=0;
        page=0;
        game.pauseOrResume();
    }
}
