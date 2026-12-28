#include "Player.h"
#include "raymath.h"
#include <algorithm>

void Player::enterRoom(Vector2 spawn, bool newBattle) {
    center = spawn;
    rollDirection = {};
    rollLeft = 0;
    shield=newBattle && stats.seal;
    if (newBattle) protection = Balance::entryProtection;
}

void Player::attack(Combat& combat) {
    if (!rolling() && stats.hp > 0) weapons[active]->attack(center, aim, combat, stats);
}

void Player::takeHit(int damage) {
    if (isInvincible() || stats.hp == 0) return;
    if (damage<=0) return;
    if (shield) shield=false;
    else stats.hp = std::max(0, stats.hp - damage);
    protection = Balance::hurtProtection;
}

void Player::faceMouse(Vector2 mouse) {
    Vector2 offset = Vector2Subtract(mouse, center);
    if (Vector2LengthSqr(offset) > 0) aim = Vector2Normalize(offset);
}

void Player::move(Vector2 direction, float distance) {
    using namespace Balance;
    center = Vector2Add(center, Vector2Scale(direction, distance));
    center = clampCenter(center, radius);
}

void Player::update(float dt, Vector2 movement, Vector2 mouse, bool rollPressed, bool mouseValid) {
    using namespace Balance;
    dt = std::clamp(dt, 0.0f, maxFrameTime);
    for (auto& weapon : weapons) weapon->tick(dt);
    if (mouseValid) faceMouse(mouse);
    movement = Vector2Normalize(movement);
    if (rollPressed && cooldownLeft <= 0) {
        rollDirection = Vector2LengthSqr(movement) > 0 ? movement : aim;
        rollLeft = stats.frozenTime ? extendedRollDuration : rollDuration;
        cooldownLeft = stats.rollDelay;
    }

    // A roll can finish partway through a frame. Walk for the remaining time.
    const float rolling = std::min(dt, rollLeft);
    move(rollDirection, (stats.frozenTime ? extendedRollSpeed : rollSpeed) * rolling);
    move(movement, stats.speed * (dt - rolling));
    // Ignore rounding errors smaller than a microsecond at the end of a timer.
    constexpr float epsilon = 0.000001f;
    protection = protection <= dt + epsilon ? 0 : protection - dt;
    rollLeft = rollLeft <= dt + epsilon ? 0 : rollLeft - dt;
    cooldownLeft = cooldownLeft <= dt + epsilon ? 0 : cooldownLeft - dt;
    if (mouseValid) faceMouse(mouse);
}
