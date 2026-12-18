#pragma once
#include "Enemy.h"
#include <array>
#include <memory>

struct Arrow {
    Vector2 tip;
    Vector2 direction;
};

struct Combat {
    std::array<std::unique_ptr<Enemy>, 2> enemies{
        std::make_unique<Chaser>(), std::make_unique<Shooter>()};
    std::vector<Shot> shots;
    std::vector<Arrow> arrows;
    Vector2 slashOrigin{};
    float slashAngle = 0;
    float slashLeft = 0;
    void update(float dt, Player& player);
};

class Weapon {
public:
    virtual ~Weapon() = default;
    virtual void attack(Vector2 origin, Vector2 aim, Combat& combat) = 0;
    virtual const char* name() const = 0;
    void tick(float dt);
protected:
    float cooldown = 0;
};

class Sword : public Weapon {
public:
    void attack(Vector2 origin, Vector2 aim, Combat& combat) override;
    const char* name() const override { return "SWORD"; }
};

class Bow : public Weapon {
public:
    void attack(Vector2 origin, Vector2 aim, Combat& combat) override;
    const char* name() const override { return "BOW"; }
};
