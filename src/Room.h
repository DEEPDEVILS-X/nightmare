#pragma once
#include "Player.h"
#include "Dungeon.h"
#include <algorithm>
#include <random>
#include <cassert>

enum class Screen { Title, Battle, Paused, Reward, Chest, LevelUp, Descending, Victory, Defeat };

struct Room {
    explicit Room(unsigned seed = std::random_device{}()) : rng(seed) {}

    Experience experience;
    bool choosing() const { return screen==Screen::Reward || screen==Screen::Chest || screen==Screen::LevelUp; }
    const std::vector<Upgrade>& offers() const;
    int rewardLayers() const {
        return screen==Screen::Reward && currentRoom().kind==Dungeon::Kind::Elite ? 2 : 1;
    }
    void choose(int index);
    void openLevelUp();
    Screen screen = Screen::Title;
    Player player;
    Combat combat;
    int floorNumber = 1;
    int kills = 0;
    static constexpr int floorCount = Dungeon::floorCount;
    bool exploring() const { return !map.rooms.empty(); }
    const Dungeon::Floor& currentFloor() const { return map; }
    const Dungeon::Room& currentRoom() const { return map.rooms.at(roomId); }
    int visitedCount() const;
    int roomCount() const { return static_cast<int>(map.rooms.size()); }
    bool locked() const { return encounterActive; }
    bool nearObject() const;
    int nearbyDoor() const;

    void start();
#ifndef NDEBUG
    void testBoss(int number);
    void testElite(int number);
#endif
    void returnToTitle();
    void pauseOrResume();
    bool hasStairs() const;
    bool confirming() const { return confirmStairs; }
    float gateOpening() const {
        float t = std::min(1.f, gateTime / Balance::gateOpenTime);
        return t*t*(3-2*t);
    }
    bool pendingElite() const;
    const Boss* liveBoss() const;
    void update(float dt, Vector2 movement, Vector2 mouse, bool roll, bool swap, bool attack,
                bool mouseValid = true, bool useDown = false, bool drinkPressed = false, bool cycle = false);

private:
    Screen afterLevel = Screen::Battle;
    std::vector<Upgrade> levelChoices;
    std::vector<Upgrade> drawOptions(bool level,bool elite) const;
    void openShrine();
    void openChest();
    void settleDeaths();
    std::mt19937 rng;
    unsigned runSeed = 0;
    Dungeon::Floor map{};
    int roomId = 0;
    bool encounterActive = false;
    bool useHeld = false;
    bool confirmStairs = false;
    float gateTime = 0;
    void beginRun(int number);
    void loadFloor(int number, bool atBoss);
    bool interact();
    void enterRoom(int id, Vector2 spawn);
    void finishEncounter();
};
