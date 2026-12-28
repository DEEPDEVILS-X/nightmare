#pragma once
#include "Weapon.h"
#include <memory>

class Player {
public:
    void update(float dt, Vector2 movement, Vector2 mouse, bool rollPressed, bool mouseValid = true);
    void switchWeapon() { active = 1 - active; }
    WeaponId activeId() const { return usingBow() ? stats.rangedId : stats.meleeId; }
    bool usingBow() const { return active == 1; }
    Vector2 rollHeading() const { return rollDirection; }
    void attack(Combat& combat);

    Vector2 position() const { return center; }
    Vector2 facing() const { return aim; }
    int health() const { return stats.hp; }
    const RunStats& attributes() const { return stats; }
    bool upgrade(Upgrade choice) { return stats.apply(choice); }
    void drinkPotion() { if (!rolling()) stats.drink(); }
    void onClear() { shield=false; stats.onClear(); }
    bool shieldReady() const { return shield; }
    float cooldown() const { return cooldownLeft; }
    bool rolling() const { return rollLeft > 0; }
    bool isInvincible() const { return rolling() || protection > 0; }
    void takeHit(int damage = Balance::enemyDamage);
    void enterRoom(Vector2 spawn, bool newBattle);

private:
    std::array<std::unique_ptr<Weapon>, 2> weapons{
        std::make_unique<Sword>(), std::make_unique<Bow>()};
    int active = 0;
    Vector2 center = Balance::playerSpawn;
    Vector2 aim{1, 0};
    Vector2 rollDirection{};
    RunStats stats;
    bool shield=false;
    float rollLeft = 0;
    float protection = 0;
    float cooldownLeft = 0;

    void move(Vector2 direction, float distance);
    void faceMouse(Vector2 mouse);
};
