#pragma once
#include "Balance.h"
#include <vector>

class Player;
struct Shot {
    Vector2 center;
    Vector2 direction;
    int damage = Balance::enemyDamage;
    float speed = Balance::shotSpeed;
};

enum class Phase { Chase, Windup, Track, Locked, Recover };

class Enemy {
public:
    virtual ~Enemy() = default;
    virtual void update(float dt, Player& player, std::vector<Shot>& shots) = 0;
    void takeDamage(int damage);

    Vector2 center;
    Vector2 aim{1, 0};
    int hp = Balance::enemyHealth;
    float hitRadius = Balance::enemyRadius;
    float flash = 0;
    Phase phase;
    float timer;
    const bool ranged;

protected:
    Enemy(Vector2 spawn, bool shooter)
        : center(spawn), phase(shooter ? Phase::Track : Phase::Chase),
          timer(shooter ? Balance::trackTime : 0), ranged(shooter) {}
    void face(Vector2 point);
};

class Chaser : public Enemy {
public:
    explicit Chaser(Vector2 spawn) : Enemy(spawn, false) {}
    void update(float dt, Player& player, std::vector<Shot>& shots) override;
};

class Shooter : public Enemy {
public:
    explicit Shooter(Vector2 spawn) : Enemy(spawn, true) {}
    void update(float dt, Player& player, std::vector<Shot>& shots) override;
};

class Boss : public Enemy {
public:
    enum class State { WarnDash, Dash, AfterDash, WarnBurst, AfterBurst };
    explicit Boss(Vector2 playerPosition, Vector2 spawn = Balance::bossSpawn,
                  int health = Balance::bossHealth);
    const int maxHp;
    void update(float dt, Player& player, std::vector<Shot>& shots) override;
    static Vector2 burstDirection(int index);

    State state = State::WarnDash;
    Vector2 destination{};

private:
    void lockDash(Vector2 playerPosition);
    bool dashHit = false;
};
