#pragma once
#include "Player.h"
#include <algorithm>

enum class Screen { Title, Battle, Paused, Cleared, Defeat };

struct Room {
    Screen screen = Screen::Title;
    Player player;
    Combat combat;

    void start() {
        player = Player{};
        combat = Combat{};
        combat.update(0, player); // Aim the first warning line before the first draw.
        screen = Screen::Battle;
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

        if (player.health() == 0) screen = Screen::Defeat;
        else if (std::all_of(combat.enemies.begin(), combat.enemies.end(),
                             [](const auto& enemy) { return enemy->hp == 0; })) {
            screen = Screen::Cleared;
        }
    }
};
