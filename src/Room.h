#pragma once
#include "Player.h"
#include <algorithm>
#include <random>
#include <cassert>

enum class Screen { Title, Battle, Paused, Reward, Cleared, Victory, Defeat };

struct Room {
    explicit Room(unsigned seed = std::random_device{}()) : rng(seed) {}

    std::array<Upgrade, 3> offers{};
    int selected = -1;
    Screen screen = Screen::Title;
    Player player;
    Combat combat;
    int floorNumber = 1;
    int kills = 0;
    static constexpr int floorCount = static_cast<int>(Balance::floors.size());

    void start() {
        player = Player{};
        selected = -1;
        floorNumber = 1;
        kills = 0;
        loadFloor();
    }

#ifndef NDEBUG
    void testBoss() {
        player = Player{};
        selected = -1;
        floorNumber = floorCount;
        kills = 0;
        loadFloor();
    }
#endif

    void returnToTitle() {
        combat = Combat{};
        screen = Screen::Title;
    }

    void choose(int index) {
        if (screen != Screen::Reward || index < 0 || index >= static_cast<int>(offers.size())) return;
        selected = index;
        player.upgrade(offers[index]);
        screen = Screen::Cleared;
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

    void update(float dt, Vector2 movement, Vector2 mouse, bool roll, bool swap, bool attack,
                bool mouseValid = true) {
        if (screen != Screen::Battle) return;
        dt = std::clamp(dt, 0.0f, Balance::maxFrameTime);
        player.update(dt, movement, mouse, roll && mouseValid, mouseValid);
        if (swap) player.switchWeapon();
        combat.update(dt, player);
        if (attack && mouseValid) player.attack(combat);

        // Remove defeated enemies only after attacks and collisions have finished.
        auto& enemies = combat.enemies;
        auto dead = std::remove_if(enemies.begin(), enemies.end(),
                                   [](const auto& enemy) { return enemy->hp == 0; });
        kills += static_cast<int>(enemies.end() - dead);
        enemies.erase(dead, enemies.end());
        if (player.health() == 0) screen = Screen::Defeat;
        else if (enemies.empty()) {
            if (floorNumber == floorCount) screen = Screen::Victory;
            else offerRewards();
        }
        if (screen == Screen::Victory || screen == Screen::Defeat) combat = Combat{};
    }

private:
    std::mt19937 rng;

    void offerRewards() {
        std::array<Upgrade, 6> pool{Upgrade::Damage, Upgrade::Health, Upgrade::Speed,
                                    Upgrade::Reach, Upgrade::Spread, Upgrade::Roll};
        std::shuffle(pool.begin(), pool.end(), rng);
        std::copy_n(pool.begin(), offers.size(), offers.begin());
        selected = -1;
        screen = Screen::Reward;
    }

    void loadFloor() {
        combat = Combat{};
        const auto floor = Balance::floors[floorNumber - 1];
        // All four corners are equally far from the current central entrance.
        // Keep the table order for ties, with the Boss in the northeast.
        if (floor.boss) combat.enemies.push_back(std::make_unique<Boss>(player.position()));
        for (int i = 0; i < floor.chasers; ++i)
            combat.enemies.push_back(std::make_unique<Chaser>(Balance::spawnPoints[i]));
        for (int i = 0; i < floor.shooters; ++i)
            combat.enemies.push_back(std::make_unique<Shooter>(Balance::spawnPoints[floor.chasers + i]));
        assert(Balance::insideRoom(player.position(), Balance::radius));
        for (const auto& enemy : combat.enemies)
            assert(Balance::insideRoom(enemy->center, enemy->hitRadius));
        combat.update(0, player);
        screen = Screen::Battle;
    }
};
