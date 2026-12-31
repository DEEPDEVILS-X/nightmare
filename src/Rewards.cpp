#include "Room.h"

namespace {
bool ownedWeapon(const Player& player, Upgrade reward) {
    auto type=weaponReward(reward);
    if (!type) return false;
    const auto& list=player.collection(Balance::baseWeapon(*type).ranged());
    return std::any_of(list.begin(),list.end(),
                       [&](const WeaponInstance& item) { return item.type==*type; });
}
}

void Room::openChest() {
    auto& chest = map.rooms.at(roomId);
    if (chest.claimed) return;
    auto& choices = chest.chestOffers;
    auto eligible = [this](Upgrade item) {
        if (ownedWeapon(player,item)) return false;
        RunStats preview = player.attributes();
        return preview.apply(item);
    };
    if (choices.empty()) {
        std::seed_seq seed{runSeed,unsigned(floorNumber),unsigned(roomId),unsigned(chest.kind)};
        std::mt19937 draw(seed);
        std::vector<Upgrade> items;
        for (auto item : Balance::chestItems)
            if (eligible(item)) items.push_back(item);
        std::shuffle(items.begin()+(floorNumber==1 ? 1 : 0),items.end(),draw);
        auto takeItem=[&] {
            choices.push_back(items.front());
            items.erase(items.begin());
        };
        takeItem();
        for (bool ranged : {false,true}) {
            auto preferred=ranged ? Upgrade::PoisonBow : Upgrade::HolySword;
            if (floorNumber==1 && eligible(preferred)) {
                choices.push_back(preferred);
                continue;
            }
            std::vector<Upgrade> gear;
            for (auto item : Balance::chestGear)
                if (Balance::baseWeapon(*weaponReward(item)).ranged()==ranged && eligible(item))
                    gear.push_back(item);
            // Never duplicate owned gear. Three distinct consumables are always available.
            if (gear.empty()) takeItem();
            else choices.push_back(gear[std::uniform_int_distribution<std::size_t>(0,gear.size()-1)(draw)]);
        }
    }
    // Recheck saved and elite offers without rerolling the other cards.
    choices.erase(std::remove_if(choices.begin(),choices.end(),
                  [&](Upgrade item) { return ownedWeapon(player,item); }),choices.end());
    if (chest.kind!=Dungeon::Kind::Elite && std::none_of(choices.begin(),choices.end(),eligible))
        choices = {Upgrade::Crystal};
    screen = Screen::Chest;
}

std::vector<Upgrade> Room::drawOptions(bool level,bool elite,std::size_t& target) {
    // Pending levels are FIFO. Gaining more XP never changes the oldest ordinal.
    unsigned ordinal=level ? unsigned(experience.level-experience.pending) : unsigned(floorNumber);
    std::seed_seq seed{runSeed,level ? 1u : 2u,ordinal,level ? 0u : unsigned(roomId)};
    std::mt19937 rngForCards(seed);
    std::vector<Upgrade> basic,special;
    for (auto card : Balance::blessings) {
        if (elite && (card.id==Upgrade::FrozenTime || card.id==Upgrade::Seal)) continue;
        (card.passive ? special : basic).push_back(card.id);
    }
    auto take=[&](std::vector<Upgrade>& pool) {
        auto i=std::uniform_int_distribution<std::size_t>(0,pool.size()-1)(rngForCards);
        auto card=pool[i];
        pool.erase(pool.begin()+i);
        return card;
    };
    std::vector<Upgrade> result;
    if (elite) result={Upgrade::FrozenTime,Upgrade::Seal};
    else result={take(basic),take(special)};

    target=0;
    bool mastery=(!elite && misses==2) || std::uniform_int_distribution<int>(0,99)(rngForCards)<40;
    if (!elite) misses=mastery ? 0 : misses+1;
    if (mastery) {
        target=player.current(player.usingBow()).number;
        masteryCycle=(masteryCycle+1)%3;
        if (masteryCycle==0) {
            std::vector<std::size_t> others;
            for (bool ranged:{false,true})
                for (const auto& item:player.collection(ranged))
                    if (item.number!=target) others.push_back(item.number);
            if (!others.empty())
                target=others[std::uniform_int_distribution<std::size_t>(0,others.size()-1)(rngForCards)];
        }
        result.push_back(Upgrade::Mastery);
    } else {
        basic.insert(basic.end(),special.begin(),special.end());
        result.push_back(take(basic));
    }
    return result;
}

std::size_t Room::masteryTarget() const {
    if (screen==Screen::LevelUp) return levelTarget;
    return screen==Screen::Reward ? currentRoom().masteryTarget : 0;
}

void Room::openShrine() {
    auto& shrine=map.rooms.at(roomId);
    if (shrine.claimed) return;
    if (shrine.shrineOffers.empty()) shrine.shrineOffers=drawOptions(false,shrine.eliteShrine,shrine.masteryTarget);
    screen=Screen::Reward;
}

const std::vector<Upgrade>& Room::offers() const {
    if (screen==Screen::LevelUp) return levelChoices;
    if (screen==Screen::Chest) return currentRoom().chestOffers;
    return currentRoom().shrineOffers;
}

void Room::settleDeaths() {
    // Read each victim before remove_if moves (and may destroy) unique_ptrs.
    combat.resolveBursts(player);
    auto& enemies = combat.enemies;
    int defeated = 0, points = 0;
    for (const auto& enemy : enemies) {
        if (enemy->hp>0) continue;
        ++defeated;
        points += enemy->xpReward();
    }
    const int oldLevel = experience.level;
    if (defeated) {
        enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
            [](const auto& enemy) { return enemy->hp<=0; }), enemies.end());
        kills += defeated;
        experience.gain(points);
    }
    if (player.health()==0) {
        wave={};
        screen = Screen::Defeat;
        encounterActive = false;
        combat = Combat{};
        return;
    }
    // Resolve victory first so closing the level panel restores the right screen.
    if (encounterActive && defeated && enemies.empty()) {
        if (wave.count) {
            combat.shots.clear();
            warnWave();
        } else finishEncounter();
    }
    if (experience.level>oldLevel) openLevelUp();
}

void Room::openLevelUp() {
    if (experience.pending==0 || (screen!=Screen::Battle && screen!=Screen::Victory)) return;
    if (levelChoices.empty()) levelChoices=drawOptions(true,false,levelTarget);
    afterLevel = screen;
    screen = Screen::LevelUp;
}

void Room::choose(int index) {
    if (!choosing() || index<0 || index>=int(offers().size())) return;
    if (screen!=Screen::LevelUp && (currentRoom().claimed || !nearObject())) return;
    auto choice=offers()[index];
    if (screen==Screen::Chest && ownedWeapon(player,choice)) return;
    if (choice==Upgrade::Mastery) {
        if (!player.specialize(masteryTarget(),rewardLayers())) return;
    } else {
        for (int i=0;i<rewardLayers();++i)
            if (!player.upgrade(choice)) return;
    }

    if (screen==Screen::LevelUp) {
        levelChoices.clear();
        --experience.pending;
        if (experience.pending==0) screen = afterLevel;
        else levelChoices=drawOptions(true,false,levelTarget);
    } else {
        map.rooms[roomId].claimed = true;
        screen = Screen::Battle;
    }
}
