#include "Enemy.h"
#include "Player.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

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
            center = Vector2Add(center, Vector2Scale(aim, step));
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
