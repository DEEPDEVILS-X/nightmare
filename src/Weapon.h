#pragma once
#include "Enemy.h"
#include "Upgrade.h"
#include <array>
#include <memory>

struct Arrow {
    Vector2 tip;
    Vector2 direction;
    int damage;
};

struct Combat {
    std::vector<std::unique_ptr<Enemy>> enemies;
    std::vector<Shot> shots;
    std::vector<Arrow> arrows;
    Vector2 slashOrigin{};
    float slashAngle = 0;
    float slashRadius = 0;
    float slashLeft = 0;
    std::vector<Vector2> slashContacts; // World positions captured at impact, even for lethal hits.
    void update(float dt, Player& player);
};

class Weapon {
public:
    virtual ~Weapon() = default;
    virtual void attack(Vector2 origin, Vector2 aim, Combat& combat, const RunStats& stats) = 0;
    virtual const char* name() const = 0;
    void tick(float dt);
protected:
    float cooldown = 0;
};

class Sword : public Weapon {
public:
    void attack(Vector2 origin, Vector2 aim, Combat& combat, const RunStats& stats) override;
    const char* name() const override { return "SWORD"; }
};

class Bow : public Weapon {
public:
    void attack(Vector2 origin, Vector2 aim, Combat& combat, const RunStats& stats) override;
    const char* name() const override { return "BOW"; }
};
