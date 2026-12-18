#pragma once
#include "Balance.h"

class Player {
public:
    void update(float dt, Vector2 movement, Vector2 mouse, bool rollPressed);

    Vector2 position() const { return center; }
    Vector2 facing() const { return aim; }
    int health() const { return hp; }
    float cooldown() const { return cooldownLeft; }
    bool isInvincible() const { return rollLeft > 0; }

private:
    Vector2 center{Balance::width / 2.0f, Balance::room.y + Balance::room.height / 2};
    Vector2 aim{1, 0};
    Vector2 rollDirection{};
    int hp = Balance::maxHealth;
    float rollLeft = 0;
    float cooldownLeft = 0;

    void move(Vector2 direction, float distance);
    void faceMouse(Vector2 mouse);
};
