#pragma once
#include "Enemy.h"
#include "Upgrade.h"
#include <array>
#include <memory>

enum class DamageSource { Direct, Wave, Shock, Poison, Splash, Corrosion, Soul, Bell, BloodBurst };
struct HitEffects {
    int leechPercent=0, corrosion=0;
};

struct Arrow {
    Vector2 tip;
    Vector2 direction;
    int damage;
    float speed;
    UnitId attacker = playerId;
    HitEffects effects{};
    UnitId target=noAttacker; // Only homing arrows carry a target.
    double lifetime=0;
    WeaponId weapon=WeaponId::BoneBow;
    std::size_t instance=0;
    double power=0;
    int poison=0, bounces=0;
    std::vector<UnitId> segmentHits;
    float distanceLeft=0;
    bool returning=false;
    double poisonTime=0, returnRatio=1;
    float blastRadius=0;
};

struct DelayedStrike {
    WeaponId weapon;
    Vector2 origin, aim;
    float delay, reach, angle;
    int damage;
    HitEffects effects;
};

struct Combat {
    std::vector<DelayedStrike> pending;
    WeaponId slashWeapon=WeaponId::Rapier;
    bool reverseSlash=false;
    std::vector<std::unique_ptr<Enemy>> enemies;
    std::vector<Shot> shots;
    std::vector<Arrow> arrows;
    // Cosmetic only. Damage is resolved once, before the ring expands.
    struct Blast {
        Vector2 center;
        float radius;
        DamageSource source;
        static constexpr float duration=.32f;
        float left=duration;
    };
    std::vector<Blast> blasts;
    Enemy* living(UnitId id) const;
    void triggerPassives(float dt,Player& player);
    Vector2 slashOrigin{};
    float slashAngle = 0;
    float slashArc = 0;
    float slashRadius = 0;
    float slashLeft = 0;
    std::vector<Vector2> slashContacts; // World positions captured at impact, even for lethal hits.
    void resolveBursts(Player& player);
    void update(float dt, Player& player, bool locked=false);
};

class Weapon {
public:
    virtual ~Weapon() = default;
    virtual void attack(Vector2 origin, Vector2 aim, Combat& combat, RunStats& stats, int roll=99) = 0;
    void tick(float dt);
    float remaining() const { return cooldown; }
protected:
    float cooldown = 0;
};

class Sword : public Weapon {
public:
    void attack(Vector2 origin, Vector2 aim, Combat& combat, RunStats& stats, int roll=99) override;
};

class Bow : public Weapon {
    bool extraLeft=true;
    std::size_t instance;
public:
    explicit Bow(std::size_t number=0) : instance(number) {}
    void attack(Vector2 origin, Vector2 aim, Combat& combat, RunStats& stats, int roll=99) override;
};
