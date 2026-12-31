#pragma once
#include "Weapon.h"
#include <memory>
#include <random>

struct WeaponInstance {
    std::size_t number;
    WeaponId type;
    int level;
    std::unique_ptr<Weapon> weapon;
};

class Player {
public:
    explicit Player(unsigned seed=5489u);
    void update(float dt, Vector2 movement, Vector2 mouse, bool rollPressed, bool mouseValid = true);
    void switchWeapon() { active = 1 - active; }
    void cycleWeapon();
    const auto& collection(bool ranged) const { return weapons[ranged]; }
    std::size_t cursor(bool ranged) const { return selected[ranged]; }
    const WeaponInstance& current(bool ranged) const { return weapons[ranged].at(selected[ranged]); }
    const WeaponInstance& nextWeapon() const {
        const auto& list=weapons[active];
        return list[(selected[active]+1)%list.size()];
    }
    WeaponId activeId() const { return current(usingBow()).type; }
    float attackDelay() const { return sharedDelay; }
    bool usingBow() const { return active == 1; }
    Vector2 rollHeading() const { return rollDirection; }
    void attack(Combat& combat);

    Vector2 position() const { return center; }
    Vector2 facing() const { return aim; }
    int health() const { return stats.hp; }
    const RunStats& attributes() const { return stats; }
    bool upgrade(Upgrade choice);
    const WeaponInstance* instance(std::size_t number) const;
    bool specialize(std::size_t number,int layers);
    void drinkPotion() { if (!rolling()) stats.drink(); }
    void onClear() { shield=0; stats.onClear(); }
    double secondsLeft(Upgrade id) const { return Balance::passivePeriod-progress.at(Balance::blessingIndex(id)); }
    std::uint64_t charges() const { return mirrorCharges; }
    int shields() const { return shield; }
    bool shieldReady() const { return shield; }
    float cooldown() const { return cooldownLeft; }
    bool rolling() const { return rollLeft > 0; }
    bool isInvincible() const { return rolling() || protection > 0; }
    DamageResult takeHit(int damage = Balance::enemyDamage, UnitId attacker = noAttacker, Enemy* source=nullptr);
    void enterRoom(Vector2 spawn, bool newBattle);

private:
    friend struct Combat;
    std::mt19937 attackRng;
    void collect(WeaponId type);
    std::array<std::vector<WeaponInstance>,2> weapons;
    std::array<std::size_t,2> selected{};
    std::size_t nextNumber = 1;
    float sharedDelay = 0;
    int active = 0;
    Vector2 center = Balance::playerSpawn;
    Vector2 aim{1, 0};
    Vector2 rollDirection{};
    RunStats stats;
    int shield=0;
    std::uint64_t mirrorCharges=0;
    std::array<double,Balance::blessings.size()> progress{};
    bool due(Upgrade id,float dt);
    float rollLength=0, rollGuard=0;
    double attackCredit=0;
    bool held=false;
    float rollLeft = 0;
    float protection = 0;
    float cooldownLeft = 0;

    void move(Vector2 direction, float distance);
    void faceMouse(Vector2 mouse);
};
