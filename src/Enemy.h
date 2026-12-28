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
    const int maxHp;
    int hp;
    int shotCount=1;
    Vector2 shotDirection(int index) const;
    bool elite=false;
    float strikeLeft=0;
    Vector2 strikeAim{};
    float hitRadius = Balance::enemyRadius;
    float flash = 0;
    Phase phase;
    float timer;
    const bool ranged;

protected:
    Enemy(Vector2 spawn, bool shooter, int health=Balance::enemyHealth)
        : center(spawn), maxHp(health), hp(health), phase(shooter ? Phase::Track : Phase::Chase),
          timer(shooter ? Balance::trackTime : 0), ranged(shooter) {}
    void face(Vector2 point);
    bool approach(float dt, Vector2 target);
    void strike(Player& player,int damage);
    void fire(std::vector<Shot>& shots,int damage) const;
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

class Elite : public Enemy {
public:
    enum class Type { Hound, Eye, Executioner };
    explicit Elite(Vector2 spawn, Type type);
    void update(float dt, Player& player, std::vector<Shot>& shots) override;
    const Type type;
private:
    bool secondSwing=false;
    bool nextVolley=false;
};

class Boss : public Enemy {
public:
    enum class State { WarnDash, Dash, AfterDash, WarnBurst, AfterBurst };
    explicit Boss(Vector2 playerPosition, Vector2 spawn = Balance::bossSpawn,
                  int health = Balance::bossHealth);
    void update(float dt, Player& player, std::vector<Shot>& shots) override;
    Vector2 burstDirection(int index) const { return rays.at(index); }

    State state = State::WarnDash;
    Vector2 destination{};

private:
    void lockDash(Vector2 playerPosition);
    bool dashHit = false;
    bool shifted = false;
    std::array<Vector2,Balance::burstCount> rays{};
};
