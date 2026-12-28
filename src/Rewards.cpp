#include "Room.h"

void Room::openChest() {
    auto& chest = map.rooms.at(roomId);
    if (chest.claimed) return;
    auto& choices = chest.chestOffers;
    auto eligible = [this](Upgrade item) {
        RunStats preview = player.attributes();
        return preview.apply(item);
    };
    if (choices.empty()) {
        for (auto item : {Upgrade::Potion,Upgrade::Whetstone,Upgrade::Frenzy,Upgrade::Heart})
            if (eligible(item)) choices.push_back(item);

        std::seed_seq seed{runSeed,unsigned(floorNumber),unsigned(roomId),unsigned(chest.kind)};
        std::mt19937 draw(seed);
        // Potion is first in the pool whenever it fits in the bag.
        auto first = choices.begin();
        if (floorNumber==1 && first!=choices.end() && *first==Upgrade::Potion) ++first;
        std::shuffle(first,choices.end(),draw);
        std::vector<Upgrade> gear;
        for (auto item : {Upgrade::Scythe,Upgrade::Crossbow})
            if (eligible(item)) gear.push_back(item);
        if (!gear.empty()) {
            if (choices.size()>1) choices.resize(1);
            std::shuffle(gear.begin(),gear.end(),draw);
            choices.push_back(gear.front());
        } else if (choices.size()>2) choices.resize(2);
    }
    // Keep disabled slots in place unless the entire saved offer has expired.
    if (chest.kind!=Dungeon::Kind::Elite && std::none_of(choices.begin(),choices.end(),eligible))
        choices = {Upgrade::Crystal};
    screen = Screen::Chest;
}

void Room::openShrine() {
    auto& shrine = map.rooms.at(roomId);
    if (shrine.claimed) return;
    auto& choices = shrine.shrineOffers;
    if (choices.empty()) {
        // A room's draw is independent of combat, visits and the order of exploration.
        std::seed_seq seed{runSeed, unsigned(floorNumber), unsigned(roomId), unsigned(shrine.kind)};
        std::mt19937 draw(seed);
        const auto& stacks = player.attributes().stacks;
        for (std::size_t i=0; i<shrineLimits.size(); ++i)
            if (stacks[i]<shrineLimits[i]) choices.push_back(static_cast<Upgrade>(i));
        std::shuffle(choices.begin(),choices.end(),draw);
        if (choices.size()>3) choices.resize(3);
    }
    screen = Screen::Reward;
}

const std::vector<Upgrade>& Room::offers() const {
    static const std::vector<Upgrade> levelChoices{
        Upgrade::SwordPower, Upgrade::ArrowPower, Upgrade::Vitality};
    if (screen==Screen::LevelUp) return levelChoices;
    if (screen==Screen::Chest) return currentRoom().chestOffers;
    return currentRoom().shrineOffers;
}

void Room::awardKills(int count) {
    int points = Balance::normalXP;
    if (currentRoom().kind==Dungeon::Kind::Elite) points = Balance::eliteXP;
    if (currentRoom().kind==Dungeon::Kind::Boss) points = Balance::bossXP;
    int oldLevel = experience.level;
    experience.gain(count*points);
    if (experience.level>oldLevel) openLevelUp();
}

void Room::openLevelUp() {
    if (experience.pending==0 || (screen!=Screen::Battle && screen!=Screen::Victory)) return;
    afterLevel = screen;
    screen = Screen::LevelUp;
}

void Room::choose(int index) {
    if (!choosing() || index<0 || index>=int(offers().size())) return;
    if (screen!=Screen::LevelUp && (currentRoom().claimed || !nearObject())) return;
    if (!player.upgrade(offers()[index])) return;

    if (screen==Screen::LevelUp) {
        --experience.pending;
        if (experience.pending==0) screen = afterLevel;
    } else {
        map.rooms[roomId].claimed = true;
        screen = Screen::Battle;
    }
}
