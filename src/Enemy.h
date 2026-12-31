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
enum class Phase { Chase, Windup, Track, Locked, AimPause, Recover };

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
    const Balance::OrdinaryEnemyStats tuning;
    const int maxHp;
    int hp;
    struct Corrosion {
        int damage=0;
        double remaining=0, nextTick=0;
    } corrosion;
    struct Poison {
        std::size_t instance;
        int damage;
        double remaining, nextTick;
    };
    std::vector<Poison> poisons;
    bool canBurst=true;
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
    Enemy(Vector2 spawn, EnemyKind category, bool shooter, int health,
          Balance::OrdinaryEnemyStats stats=Balance::ordinary)
        : id(nextId++), kind(category), center(spawn), tuning(stats), maxHp(health), hp(health),
          elite(category==EnemyKind::Elite), phase(shooter ? Phase::Track : Phase::Chase),
          timer(shooter ? Balance::trackTime : 0), ranged(shooter) {}
    void face(Vector2 point);
    bool approach(float dt, Vector2 target,float speed);
    void strike(Player& player,int damage);
};

class Chaser : public Enemy {
public:
    explicit Chaser(Vector2 spawn,Balance::OrdinaryEnemyStats stats=Balance::ordinary)
        : Enemy(spawn,EnemyKind::Chaser,false,stats.hp,stats) {}
    void update(float dt, Player& player, std::vector<Shot>& shots) override;
};

class Shooter : public Enemy {
public:
    explicit Shooter(Vector2 spawn,Balance::OrdinaryEnemyStats stats=Balance::ordinary,int ordinal=0)
        : Enemy(spawn,EnemyKind::Shooter,true,stats.hp,stats) {
        timer=stats.trackTime+ordinal*Balance::shooterStagger;
    }
    void update(float dt, Player& player, std::vector<Shot>& shots) override;
};

class Elite : public Enemy {
public:
    enum class Type { Hound, Eye, Executioner };
    explicit Elite(Vector2 spawn, Type type);
    void update(float dt, Player& player, std::vector<Shot>& shots) override;
    const Type type;
    const std::vector<Shot>& warningShots() const { return planned; }
private:
    const Balance::EliteStats& stats;
    std::vector<Shot> planned;
    bool secondSwing=false, secondVolley=false;
    void beginCycle();
    void planVolley(const Balance::Volley& volley,bool tracking=false);
};

class Boss : public Enemy {
public:
    enum class Type { Watcher, BlindLord };
    enum class Stage { Normal, Enraged };
    enum class State { WarnDash, Dash, AfterDash, WarnBurst, AfterBurst };
    explicit Boss(Vector2 playerPosition, Vector2 spawn=Balance::bossSpawn, Type type=Type::Watcher);
    void update(float dt, Player& player, std::vector<Shot>& shots) override;
    const std::vector<Shot>& warningShots() const { return planned; }
    float progress() const { return state==State::Dash ? 1.f : 1-std::clamp(timer/duration,0.f,1.f); }

    const Type type;
    Stage stage=Stage::Normal;
    State state=State::WarnDash;
    Vector2 destination{};

private:
    void beginCycle(Vector2 playerPosition);
    void lockDash(Vector2 playerPosition,float warning);
    void wait(State next,float seconds);
    void planRing();
    const Balance::BurstPattern& pattern() const;
    const Balance::BossStats& stats;
    bool dashHit=false, secondDash=false;
    float duration=1;
    int round=0;
    std::vector<Shot> planned;
};
