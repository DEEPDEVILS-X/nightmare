#pragma once
#include "Weapon.h"
#include <memory>

class Player {
public:
    void update(float dt, Vector2 movement, Vector2 mouse, bool rollPressed);
    void switchWeapon() { active = 1 - active; }
    const char* weaponName() const { return weapons[active]->name(); }
    void attack(Combat& combat);

    Vector2 position() const { return center; }
    Vector2 facing() const { return aim; }
    int health() const { return hp; }
    float cooldown() const { return cooldownLeft; }
    bool rolling() const { return rollLeft > 0; }
    bool isInvincible() const { return rolling() || protection > 0; }
    void takeHit();

private:
    std::array<std::unique_ptr<Weapon>, 2> weapons{
        std::make_unique<Sword>(), std::make_unique<Bow>()};
    int active = 0;
    Vector2 center{Balance::width / 2.0f, Balance::room.y + Balance::room.height / 2};
    Vector2 aim{1, 0};
    Vector2 rollDirection{};
    int hp = Balance::maxHealth;
    float rollLeft = 0;
    float protection = 0;
    float cooldownLeft = 0;

    void move(Vector2 direction, float distance);
    void faceMouse(Vector2 mouse);
};
