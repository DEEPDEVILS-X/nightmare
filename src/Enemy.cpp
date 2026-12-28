#include "Enemy.h"
#include "Player.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <cassert>

using namespace Balance;

void Enemy::takeDamage(int damage) {
    if (hp == 0) return;
    hp = std::max(0, hp - damage);
    flash = hitFlash;
}

void Enemy::face(Vector2 point) {
    Vector2 offset = Vector2Subtract(point, center);
    if (Vector2LengthSqr(offset) > 0) aim = Vector2Normalize(offset);
}

void Chaser::update(float dt, Player& player, std::vector<Shot>&) {
    timer -= dt;
    if (phase == Phase::Recover && timer <= 0.000001f) phase = Phase::Chase;
    Vector2 offset = Vector2Subtract(player.position(), center);
    float distance = Vector2Length(offset);
    if (phase == Phase::Chase) {
        face(player.position());
        if (distance > stopDistance + 0.001f) {
            float step = std::min(chaseSpeed * dt, distance - stopDistance);
            center = clampCenter(Vector2Add(center, Vector2Scale(aim, step)), hitRadius);
        } else {
            phase = Phase::Windup;
            timer = windup;
        }
    } else if (phase == Phase::Windup && timer <= 0.000001f) {
        if (distance <= meleeRange &&
            Vector2DotProduct(aim, offset) >= distance * std::cos(meleeAngle * 0.5f * DEG2RAD)) {
            player.takeHit();
        }
        phase = Phase::Recover;
        timer = meleeRecovery;
    }
}

void Shooter::update(float dt, Player& player, std::vector<Shot>& shots) {
    timer -= dt;
    if (phase == Phase::Track) face(player.position());
    if (timer > 0.000001f) return;
    if (phase == Phase::Track) {
        phase = Phase::Locked;
        timer = lockTime;
    } else if (phase == Phase::Locked) {
        shots.push_back({center, aim});
        phase = Phase::Recover;
        timer = shotRecovery;
    } else {
        face(player.position());
        phase = Phase::Track;
        timer = trackTime;
    }
}

Boss::Boss(Vector2 playerPosition, Vector2 spawn, int health)
    : Enemy(spawn, false), maxHp(health) {
    hp = maxHp;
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

Vector2 Boss::burstDirection(int index) {
    return Vector2Rotate({1, 0}, index * 2 * PI / burstCount);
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
            player.takeHit(bossDamage);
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
        state = State::WarnBurst;
        timer = burstWarning;
        break;
    case State::WarnBurst:
        for (int i = 0; i < burstCount; ++i)
            shots.push_back({center, burstDirection(i), bossDamage, burstSpeed});
        state = State::AfterBurst;
        timer = bossRecovery;
        break;
    case State::AfterBurst:
        lockDash(player.position());
        break;
    case State::Dash: break;
    }
}
