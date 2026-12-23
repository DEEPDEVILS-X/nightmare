#pragma once
#include "Player.h"
#include <algorithm>

enum class Screen { Title, Battle, Paused, Cleared, Victory, Defeat };

struct Room {
    Screen screen = Screen::Title;
    Player player;
    Combat combat;
    int floorNumber = 1;
    int kills = 0;
    static constexpr int floorCount = static_cast<int>(Balance::floors.size());

    void start() {
        player = Player{};
        floorNumber = 1;
        kills = 0;
        loadFloor();
    }

    void nextFloor() {
        if (screen != Screen::Cleared || floorNumber >= floorCount) return;
        ++floorNumber;
        player.enterFloor();
        loadFloor();
    }

    void pauseOrResume() {
        if (screen == Screen::Battle) screen = Screen::Paused;
        else if (screen == Screen::Paused) screen = Screen::Battle;
    }

    void update(float dt, Vector2 movement, Vector2 mouse, bool roll, bool swap, bool attack) {
        if (screen != Screen::Battle) return;
        dt = std::clamp(dt, 0.0f, Balance::maxFrameTime);
        player.update(dt, movement, mouse, roll);
        if (swap) player.switchWeapon();
        combat.update(dt, player);
        if (attack) player.attack(combat);

        // Remove defeated enemies only after attacks and collisions have finished.
        auto& enemies = combat.enemies;
        auto dead = std::remove_if(enemies.begin(), enemies.end(),
                                   [](const auto& enemy) { return enemy->hp == 0; });
        kills += static_cast<int>(enemies.end() - dead);
        enemies.erase(dead, enemies.end());
        if (player.health() == 0) screen = Screen::Defeat;
        else if (enemies.empty()) {
            screen = floorNumber == floorCount ? Screen::Victory : Screen::Cleared;
        }
    }

private:
    void loadFloor() {
        combat = Combat{};
        const auto floor = Balance::floors[floorNumber - 1];
        for (int i = 0; i < floor.chasers; ++i)
            combat.enemies.push_back(std::make_unique<Chaser>(Balance::spawnPoints[i]));
        for (int i = 0; i < floor.shooters; ++i)
            combat.enemies.push_back(std::make_unique<Shooter>(Balance::spawnPoints[floor.chasers + i]));
        combat.update(0, player);
        screen = Screen::Battle;
    }
};
