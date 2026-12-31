#pragma once
#include "Balance.h"
#include <cstdint>
#include <vector>

class Player;
using UnitId = std::uint64_t;
constexpr UnitId noAttacker = 0, playerId = 1;

struct DamageResult {
    int lostHp;
    bool killed;
    UnitId attacker;
};

inline DamageResult reduceHealth(int& hp, int damage, UnitId attacker) {
    if (hp<=0 || damage<=0) return {0,false,attacker};
    int lost = std::min(hp,damage);
    hp -= lost;
    return {lost,hp==0,attacker};
}

struct Shot {
    Vector2 center;
    Vector2 direction;
    int damage = Balance::ordinary.damage;
    float speed = Balance::ordinary.shotSpeed;
    UnitId attacker = noAttacker;
};

enum class EnemyKind { Chaser, Shooter, Elite, Boss };
enum class Phase { Chase, Windup, Track, Locked, Recover };

class Enemy {
public:
    virtual ~Enemy() = default;
    virtual void update(float dt, Player& player, std::vector<Shot>& shots) = 0;
    Enemy(const Enemy&) = delete;
    Enemy& operator=(const Enemy&) = delete;
    DamageResult takeDamage(int damage, UnitId attacker=playerId);
    int xpReward() const;

    const UnitId id;
    const EnemyKind kind;
    Vector2 center;
    Vector2 aim{1, 0};
    const int maxHp;
    int hp;
    struct Corrosion {
        int damage=0;
        double remaining=0, nextTick=0;
    } corrosion;
    bool canBurst=true;
    int shotCount=1;
    Vector2 shotDirection(int index) const;
    const bool elite;
    float strikeLeft=0;
    Vector2 strikeAim{};
    float hitRadius = Balance::enemyRadius;
    float flash = 0;
    Phase phase;
    float timer;
    const bool ranged;

protected:
    // Single game thread. IDs never depend on position in the enemy list.
    inline static UnitId nextId = playerId+1;
    Enemy(Vector2 spawn, EnemyKind category, bool shooter, int health=Balance::ordinary.hp)
        : id(nextId++), kind(category), center(spawn), maxHp(health), hp(health),
          elite(category==EnemyKind::Elite), phase(shooter ? Phase::Track : Phase::Chase),
          timer(shooter ? Balance::trackTime : 0), ranged(shooter) {}
    void face(Vector2 point);
    bool approach(float dt, Vector2 target);
    void strike(Player& player,int damage);
    void fire(std::vector<Shot>& shots,int damage) const;
};

class Chaser : public Enemy {
public:
    explicit Chaser(Vector2 spawn) : Enemy(spawn, EnemyKind::Chaser, false) {}
    void update(float dt, Player& player, std::vector<Shot>& shots) override;
};

class Shooter : public Enemy {
public:
    explicit Shooter(Vector2 spawn) : Enemy(spawn, EnemyKind::Shooter, true) {}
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
