#pragma once
#include "Balance.h"
#include <array>
#include <vector>

struct Target {
    Vector2 center;
    int hp = Balance::targetHealth;
    float flash = 0;
    float respawn = 0;
    void takeDamage(int damage);
};

struct Arrow {
    Vector2 tip;
    Vector2 direction;
};

struct Combat {
    std::array<Target, 2> targets{{Target{{820, 376}}, Target{{1050, 376}}}};
    std::vector<Arrow> arrows;
    Vector2 slashOrigin{};
    float slashAngle = 0;
    float slashLeft = 0;
    void update(float dt);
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
