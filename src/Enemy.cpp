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

bool Enemy::approach(float dt, Vector2 target,float speed) {
    face(target);
    float distance=Vector2Distance(target,center);
    if (distance<=stopDistance+.001f) return true;
    float step=std::min(speed*dt,distance-stopDistance);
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

void Chaser::update(float dt, Player& player, std::vector<Shot>&) {
    timer -= dt;
    if (phase == Phase::Recover && timer <= 0.000001f) phase = Phase::Chase;
    if (phase == Phase::Chase && approach(dt,player.position(),tuning.chaseSpeed)) {
        phase=Phase::Windup;
        timer=tuning.windup;
    } else if (phase == Phase::Windup && timer <= 0.000001f) {
        strike(player,tuning.damage);
        phase=Phase::Recover;
        timer=tuning.meleeRecovery;
    }
}

void Shooter::update(float dt, Player& player, std::vector<Shot>& shots) {
    timer -= dt;
    if (phase == Phase::Track) face(player.position());
    if (timer > 0.000001f) return;
    if (phase == Phase::Track) {
        phase = Phase::Locked;
        timer = tuning.lockTime;
    } else if (phase == Phase::Locked) {
        shots.push_back({center,aim,tuning.damage,tuning.shotSpeed,id});
        phase = Phase::Recover;
        timer = tuning.shotRecovery;
    } else {
        face(player.position());
        phase = Phase::Track;
        timer = tuning.trackTime;
    }
}

static const EliteStats& eliteStats(Elite::Type type) {
    return type==Elite::Type::Hound ? hound : type==Elite::Type::Eye ? invertedEye : executioner;
}

Elite::Elite(Vector2 spawn,Type kind)
    : Enemy(spawn,EnemyKind::Elite,kind==Type::Eye,eliteStats(kind).hp),
      type(kind),stats(eliteStats(kind)) {
    beginCycle();
}

void Elite::beginCycle() {
    secondSwing=secondVolley=false;
    phase=type==Type::Eye ? Phase::Track : Phase::Chase;
    timer=type==Type::Eye ? eyeTracking : stats.chaseLimit;
    if (phase==Phase::Track) planVolley(stats.first,true);
}

void Elite::planVolley(const Volley& volley,bool tracking) {
    // The two eye fans share one axis. Even counts fall between the odd fan's rays.
    planned.clear();
    for (int i=0;i<volley.count;++i) {
        float angle=volley.ring ? 360.f*i/volley.count : (i-(volley.count-1)*.5f)*volley.spacing;
        planned.push_back({center,Vector2Rotate(aim,angle*DEG2RAD),stats.damage,volley.speed,id});
    }
    if (!tracking) {
        phase=Phase::Locked;
        timer=volley.warning;
    }
}

void Elite::update(float dt,Player& player,std::vector<Shot>& shots) {
    constexpr float epsilon=.000002f;
    float elapsed=std::min(dt,timer);
    timer-=dt;
    if (phase==Phase::Chase) {
        bool close=approach(elapsed,player.position(),stats.speed);
        if (!close && timer>epsilon) return;
        if (!close && type==Type::Hound && Vector2Distance(center,player.position())>stopDistance+.001f) {
            planVolley(stats.first);
        } else {
            phase=Phase::Windup;
            timer=stats.windup;
        }
        return;
    }
    if (phase==Phase::Track) {
        face(player.position());
        planVolley(stats.first,timer>epsilon);
        return;
    }
    if (timer>epsilon) return;
    switch (phase) {
    case Phase::Windup:
        strike(player,stats.damage);
        if (type==Type::Executioner) {
            phase=Phase::AimPause;
            timer=executionPause;
        } else if (!secondSwing) {
            secondSwing=true;
            face(player.position());
            timer=houndSecondWindup;
        } else {
            face(player.position());
            planVolley(stats.first);
        }
        break;
    case Phase::AimPause:
        face(player.position());
        planVolley(stats.first);
        break;
    case Phase::Locked:
        shots.insert(shots.end(),planned.begin(),planned.end());
        if (!secondVolley && stats.second.count) {
            secondVolley=true;
            planVolley(stats.second);
        } else {
            planned.clear();
            phase=Phase::Recover;
            timer=stats.recovery;
        }
        break;
    case Phase::Recover:
        if (type==Type::Eye) face(player.position());
        beginCycle();
        break;
    default: break;
    }
}

static const BossStats& bossStats(Boss::Type type) {
    return type==Boss::Type::Watcher ? watcher : blindLord;
}

Boss::Boss(Vector2 playerPosition,Vector2 spawn,Type kind)
    : Enemy(spawn,EnemyKind::Boss,false,bossStats(kind).hp),type(kind),stats(bossStats(kind)) {
    hitRadius=bossRadius;
    beginCycle(playerPosition);
}

void Boss::wait(State next,float seconds) {
    state=next;
    timer=duration=seconds;
}

const BurstPattern& Boss::pattern() const {
    if (type==Type::Watcher) return watcherBurst;
    return stage==Stage::Enraged ? halfBurst : lordBurst;
}

void Boss::beginCycle(Vector2 playerPosition) {
    // Latch the phase for every dash and ring in this cycle.
    if (type==Type::BlindLord && hp<=halfHealth) stage=Stage::Enraged;
    secondDash=false;
    round=0;
    lockDash(playerPosition,stats.dashWarning);
}

void Boss::planRing() {
    const auto& ring=pattern().rings[round];
    planned.clear();
    for (int i=0;i<ring.count;++i) {
        float angle=(ring.offset+360.f*i/ring.count)*DEG2RAD;
        planned.push_back({center,Vector2Rotate({1,0},angle),stats.damage,ring.speed,id});
    }
    wait(State::WarnBurst,ring.warning);
}

void Boss::lockDash(Vector2 playerPosition,float warning) {
    face(playerPosition);
    // Stop at the first wall, keeping the entire eye inside the room.
    float distance = room.width + room.height;
    if (aim.x > 0) distance = std::min(distance, (room.x + room.width - hitRadius - center.x) / aim.x);
    if (aim.x < 0) distance = std::min(distance, (room.x + hitRadius - center.x) / aim.x);
    if (aim.y > 0) distance = std::min(distance, (room.y + room.height - hitRadius - center.y) / aim.y);
    if (aim.y < 0) distance = std::min(distance, (room.y + hitRadius - center.y) / aim.y);
    destination = clampCenter(Vector2Add(center, Vector2Scale(aim, std::max(0.0f, distance))), hitRadius);
    assert(insideRoom(destination, hitRadius));
    wait(State::WarnDash,warning);
    dashHit = false;
}

void Boss::update(float dt, Player& player, std::vector<Shot>& shots) {
    if (state == State::Dash) {
        Vector2 previous = center;
        center = Vector2MoveTowards(center, destination, stats.dashSpeed * dt);
        // Test the full segment traveled this frame, even at low frame rates.
        float along = Vector2DotProduct(Vector2Subtract(player.position(), previous), aim);
        float step = Vector2Distance(previous, center);
        Vector2 closest = Vector2Add(previous, Vector2Scale(aim, std::clamp(along, 0.0f, step)));
        if (!dashHit && !player.isInvincible() && Vector2Distance(closest, player.position()) <= hitRadius + radius) {
            player.takeHit(stats.damage,id,this);
            dashHit = true;
        }
        if (Vector2Distance(center, destination) < 0.001f) {
            if (stage==Stage::Enraged && !secondDash) {
                secondDash=true;
                lockDash(player.position(),secondDashWarning);
            } else wait(State::AfterDash,stats.afterDash);
        }
        return;
    }

    timer-=dt;
    if (timer>1e-6f) return;
    switch (state) {
    case State::WarnDash:
        state=State::Dash;
        break;
    case State::AfterDash:
        planRing();
        break;
    case State::WarnBurst:
        shots.insert(shots.end(),planned.begin(),planned.end());
        planned.clear();
        if (++round<pattern().rounds) planRing();
        else wait(State::AfterBurst,pattern().recovery);
        break;
    case State::AfterBurst:
        beginCycle(player.position());
        break;
    case State::Dash: break;
    }
}
