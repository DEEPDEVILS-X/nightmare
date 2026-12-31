#include "Enemy.h"
#include "Player.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <cassert>

using namespace Balance;

DamageResult Enemy::takeDamage(int damage, UnitId attacker) {
    auto result = reduceHealth(hp,damage,attacker);
    if (result.lostHp>0) flash = hitFlash;
    return result;
}

int Enemy::xpReward() const {
    if (kind==EnemyKind::Elite) return eliteXP;
    if (kind==EnemyKind::Boss) return bossXP;
    return normalXP;
}

void Enemy::face(Vector2 point) {
    Vector2 offset = Vector2Subtract(point, center);
    if (Vector2LengthSqr(offset) > 0) aim = Vector2Normalize(offset);
}

bool Enemy::approach(float dt, Vector2 target) {
    face(target);
    float distance=Vector2Distance(target,center);
    if (distance<=stopDistance+.001f) return true;
    float step=std::min(chaseSpeed*dt,distance-stopDistance);
    center=clampCenter(Vector2Add(center,Vector2Scale(aim,step)),hitRadius);
    return false;
}

void Enemy::strike(Player& player,int damage) {
    strikeAim=aim;
    strikeLeft=.10f;
    Vector2 offset=Vector2Subtract(player.position(),center);
    float distance=Vector2Length(offset);
    if (distance<=meleeRange &&
        Vector2DotProduct(aim,offset)>=distance*std::cos(meleeAngle*.5f*DEG2RAD))
        player.takeHit(damage,id,this);
}

Vector2 Enemy::shotDirection(int index) const {
    return Vector2Rotate(aim,(index-(shotCount-1)*.5f)*fanSpacing*DEG2RAD);
}

void Enemy::fire(std::vector<Shot>& shots,int damage) const {
    for (int i=0;i<shotCount;++i) shots.push_back({center,shotDirection(i),damage,ordinary.shotSpeed,id});
}

void Chaser::update(float dt, Player& player, std::vector<Shot>&) {
    timer -= dt;
    if (phase == Phase::Recover && timer <= 0.000001f) phase = Phase::Chase;
    if (phase == Phase::Chase && approach(dt,player.position())) {
        phase=Phase::Windup;
        timer=ordinary.windup;
    } else if (phase == Phase::Windup && timer <= 0.000001f) {
        strike(player,ordinary.damage);
        phase=Phase::Recover;
        timer=ordinary.meleeRecovery;
    }
}

void Shooter::update(float dt, Player& player, std::vector<Shot>& shots) {
    timer -= dt;
    if (phase == Phase::Track) face(player.position());
    if (timer > 0.000001f) return;
    if (phase == Phase::Track) {
        phase = Phase::Locked;
        timer = ordinary.lockTime;
    } else if (phase == Phase::Locked) {
        fire(shots,ordinary.damage);
        phase = Phase::Recover;
        timer = ordinary.shotRecovery;
    } else {
        face(player.position());
        phase = Phase::Track;
        timer = ordinary.trackTime;
    }
}

Elite::Elite(Vector2 spawn,Type kind)
    : Enemy(spawn,EnemyKind::Elite,kind==Type::Eye,kind==Type::Hound ? hound.hp :
            kind==Type::Eye ? invertedEye.hp : executioner.hp), type(kind) {
    if (type==Type::Eye) shotCount=3;
    if (type==Type::Executioner) {
        shotCount=5;
        timer=executionChase;
    }
}

void Elite::update(float dt, Player& player, std::vector<Shot>& shots) {
    timer-=dt;
    constexpr float epsilon=.000001f;
    if (phase==Phase::Chase) {
        // A kited executioner still finishes its sweep and switches to shots.
        if (approach(dt,player.position()) || (type==Type::Executioner && timer<=epsilon)) {
            phase=Phase::Windup;
            timer=windup;
        }
        return;
    }
    if (phase==Phase::Track) face(player.position());
    if (timer>epsilon) return;
    switch (phase) {
    case Phase::Windup:
        strike(player,type==Type::Hound ? hound.damage : executioner.damage);
        if (type==Type::Hound && !secondSwing) {
            secondSwing=true;
            face(player.position());
            timer=secondWindup;
            return;
        }
        secondSwing=false;
        nextVolley=type==Type::Executioner;
        phase=Phase::Recover;
        timer=nextVolley ? executionPause : meleeRecovery;
        break;
    case Phase::Track:
        phase=Phase::Locked;
        timer=lockTime;
        break;
    case Phase::Locked:
        fire(shots,type==Type::Eye ? invertedEye.damage : executioner.damage);
        nextVolley=false;
        phase=Phase::Recover;
        timer=type==Type::Eye ? shotRecovery : executionPause;
        break;
    case Phase::Recover:
        if (type==Type::Eye || nextVolley) {
            face(player.position());
            phase=Phase::Track;
            timer=trackTime;
        } else {
            phase=Phase::Chase;
            timer=executionChase;
        }
        break;
    case Phase::Chase: break;
    }
}

Boss::Boss(Vector2 playerPosition, Vector2 spawn, int health)
    : Enemy(spawn, EnemyKind::Boss, false, health) {
    hitRadius = bossRadius;
    lockDash(playerPosition);
}

void Boss::lockDash(Vector2 playerPosition) {
    face(playerPosition);
    // Stop at the first wall, keeping the entire eye inside the room.
    float distance = room.width + room.height;
    if (aim.x > 0) distance = std::min(distance, (room.x + room.width - hitRadius - center.x) / aim.x);
    if (aim.x < 0) distance = std::min(distance, (room.x + hitRadius - center.x) / aim.x);
    if (aim.y > 0) distance = std::min(distance, (room.y + room.height - hitRadius - center.y) / aim.y);
    if (aim.y < 0) distance = std::min(distance, (room.y + hitRadius - center.y) / aim.y);
    destination = clampCenter(Vector2Add(center, Vector2Scale(aim, std::max(0.0f, distance))), hitRadius);
    assert(insideRoom(destination, hitRadius));
    state = State::WarnDash;
    timer = dashWarning;
    dashHit = false;
}

void Boss::update(float dt, Player& player, std::vector<Shot>& shots) {
    if (state == State::Dash) {
        Vector2 previous = center;
        center = Vector2MoveTowards(center, destination, dashSpeed * dt);
        // Test the full segment traveled this frame, even at low frame rates.
        float along = Vector2DotProduct(Vector2Subtract(player.position(), previous), aim);
        float step = Vector2Distance(previous, center);
        Vector2 closest = Vector2Add(previous, Vector2Scale(aim, std::clamp(along, 0.0f, step)));
        if (!dashHit && !player.isInvincible() && Vector2Distance(closest, player.position()) <= hitRadius + radius) {
            player.takeHit(bossDamage,id,this);
            dashHit = true;
        }
        if (Vector2Distance(center, destination) < 0.001f) {
            state = State::AfterDash;
            timer = bossRecovery;
        }
        return;
    }

    timer -= dt;
    if (timer > 0.000001f) return;
    switch (state) {
    case State::WarnDash:
        state = State::Dash;
        break;
    case State::AfterDash:
        // Lock this volley before its warning. Damage during the warning
        // can affect only the following volley.
        if (maxHp==finalBossHealth && hp*2<=maxHp) shifted=!shifted;
        for (int i=0;i<burstCount;++i)
            rays[i]=Vector2Rotate({1,0},(i+(shifted ? .5f : 0.f))*2*PI/burstCount);
        state = State::WarnBurst;
        timer = burstWarning;
        break;
    case State::WarnBurst:
        for (int i = 0; i < burstCount; ++i)
            shots.push_back({center, burstDirection(i), bossDamage, burstSpeed, id});
        state = State::AfterBurst;
        timer = bossRecovery;
        break;
    case State::AfterBurst:
        lockDash(player.position());
        break;
    case State::Dash: break;
    }
}
