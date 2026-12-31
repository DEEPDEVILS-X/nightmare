#include "Player.h"
#include "raymath.h"
#include <algorithm>

Player::Player(unsigned seed) : attackRng(seed) {
    collect(WeaponId::Rapier);
    collect(WeaponId::BoneBow);
    active = 0;
}

void Player::collect(WeaponId type) {
    bool ranged=Balance::baseWeapon(type).ranged();
    std::unique_ptr<Weapon> weapon;
    if (ranged) weapon=std::make_unique<Bow>(nextNumber);
    else weapon=std::make_unique<Sword>();
    auto& list=weapons[ranged];
    list.push_back({nextNumber++,type,0,std::move(weapon)});
    selected[ranged]=list.size()-1;
    active=ranged;
    stats.equip(type);
}

bool Player::upgrade(Upgrade choice) {
    if (auto type=weaponReward(choice)) {
        collect(*type);
        return true;
    }
    return stats.apply(choice);
}

const WeaponInstance* Player::instance(std::size_t number) const {
    for (const auto& list:weapons)
        for (const auto& item:list)
            if (item.number==number) return &item;
    return nullptr;
}

bool Player::specialize(std::size_t number,int layers) {
    if (layers<=0) return false;
    for (bool ranged:{false,true}) {
        for (auto& item:weapons[ranged]) {
            if (item.number!=number) continue;
            item.level=RunStats::add(item.level,layers);
            if (current(ranged).number==number) stats.equip(item.type,item.level);
            return true;
        }
    }
    return false;
}

void Player::cycleWeapon() {
    selected[active]=(selected[active]+1)%weapons[active].size();
    stats.equip(activeId(),current(active).level);
}

void Player::enterRoom(Vector2 spawn, bool newBattle) {
    center = spawn;
    rollDirection = {};
    rollLeft = 0;
    shield=newBattle ? stats.layers(Upgrade::Seal) : 0;
    held=false;
    if (newBattle) protection = Balance::entryProtection;
}

void Player::attack(Combat& combat) {
    if (rolling() || stats.hp<=0) return;
    held=true;
    auto& weapon=*current(usingBow()).weapon;
    if (sharedDelay>0 || weapon.remaining()>0) return;
    // Carry only the fraction of this held frame left after cooldown elapsed.
    do {
        weapon.attack(center,aim,combat,stats,std::uniform_int_distribution<int>(0,99)(attackRng));
        double elapsed=std::min(attackCredit,double(weapon.remaining()));
        weapon.tick(float(elapsed));
        attackCredit-=elapsed;
        sharedDelay=weapon.remaining();
    } while (sharedDelay==0);
}

// Room clamps every simulation step below one period.
bool Player::due(Upgrade id,float dt) {
    if (!stats.layers(id)) return false;
    double& seconds=progress.at(Balance::blessingIndex(id));
    seconds+=dt;
    if (seconds+1e-6<Balance::passivePeriod) return false;
    seconds=std::max(0.,seconds-Balance::passivePeriod);
    return true;
}

DamageResult Player::takeHit(int damage, UnitId attacker, Enemy* source) {
    if (isInvincible() || stats.hp<=0 || damage<=0) return {0,false,attacker};
    protection = Balance::hurtProtection;
    if (mirrorCharges && attacker!=noAttacker && attacker!=playerId) {
        --mirrorCharges;
        // A shot can outlive its owner. Never redirect the reflected hit.
        if (source && source->id==attacker && source->hp>0) {
            long long amount=(1LL*std::min(stats.hp,damage)*stats.mirrorPercent()+50)/100;
            source->takeDamage(int(std::min<long long>(amount,source->hp)));
        }
        return {0,false,attacker};
    }
    if (shield) {
        --shield;
        return {0,false,attacker};
    }
    return reduceHealth(stats.hp,damage,attacker);
}

void Player::faceMouse(Vector2 mouse) {
    Vector2 offset = Vector2Subtract(mouse, center);
    if (Vector2LengthSqr(offset) > 0) aim = Vector2Normalize(offset);
}

void Player::move(Vector2 direction, float distance) {
    using namespace Balance;
    center = Vector2Add(center, Vector2Scale(direction, distance));
    center = clampCenter(center, radius);
}

void Player::update(float dt, Vector2 movement, Vector2 mouse, bool rollPressed, bool mouseValid) {
    using namespace Balance;
    dt = std::clamp(dt, 0.0f, maxFrameTime);
    attackCredit=held && !rolling() ? std::max(0.f,dt-sharedDelay) : 0;
    held=false;
    sharedDelay = sharedDelay<=dt+.000001f ? 0 : sharedDelay-dt;
    for (auto& list : weapons)
        for (auto& item : list) item.weapon->tick(dt);
    if (mouseValid) faceMouse(mouse);
    movement = Vector2Normalize(movement);
    if (rollPressed && !rolling() && cooldownLeft <= 0) {
        rollDirection = Vector2LengthSqr(movement) > 0 ? movement : aim;
        rollLeft = rollLength = stats.duration();
        rollGuard=std::max(0.f,rollLength-stats.rollDelay);
        cooldownLeft = stats.rollDelay;
    }

    // A roll can finish partway through a frame. Walk for the remaining time.
    const float rolling = std::min(dt, rollLeft);
    move(rollDirection, rolling>0 ? rollSpeed*rollDuration*(rolling/rollLength) : 0);
    move(movement, stats.speed * (dt - rolling));
    // Ignore rounding errors smaller than a microsecond at the end of a timer.
    constexpr float epsilon = 0.000001f;
    protection = protection <= dt + epsilon ? 0 : protection - dt;
    rollLeft = rollLeft <= dt + epsilon ? 0 : rollLeft - dt;
    if (rolling>0 && !rollLeft) protection=std::max(protection,rollGuard-(dt-rolling));
    cooldownLeft = cooldownLeft <= dt + epsilon ? 0 : cooldownLeft - dt;
    if (mouseValid) faceMouse(mouse);
}
