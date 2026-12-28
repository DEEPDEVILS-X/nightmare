#include "Player.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

using namespace Balance;

void Weapon::tick(float dt) {
    cooldown = std::max(0.0f, cooldown - dt);
    if (cooldown < 0.000001f) cooldown = 0;
}

void Sword::attack(Vector2 origin, Vector2 aim, Combat& combat, const RunStats& stats) {
    if (cooldown > 0) return;
    const auto weapon = stats.melee();
    cooldown = weapon.interval;
    combat.slashArc = weapon.angle;
    combat.slashOrigin = origin;
    combat.slashRadius = weapon.reach;
    combat.slashAngle = std::atan2(aim.y, aim.x) * RAD2DEG;
    combat.slashLeft = slashDuration;
    combat.slashContacts.clear();

    // Only test the target centers once, at the instant of the swing.
    for (auto& target : combat.enemies) {
        Vector2 offset = Vector2Subtract(target->center, origin);
        float distance = Vector2Length(offset);
        if (distance <= weapon.reach &&
            Vector2DotProduct(aim, offset) >= distance * std::cos(weapon.angle * 0.5f * DEG2RAD)) {
            target->takeDamage(weapon.damage);
            // Keep a value, never a pointer to a target that may die this frame.
            Vector2 normal = distance > 0 ? Vector2Normalize(offset) : aim;
            combat.slashContacts.push_back(Vector2Subtract(target->center,
                Vector2Scale(normal, target->hitRadius)));
        }
    }
}

void Bow::attack(Vector2 origin, Vector2 aim, Combat& combat, const RunStats& stats) {
    if (cooldown > 0) return;
    const auto weapon = stats.ranged();
    cooldown = weapon.interval;
    for (int i = 0; i < weapon.arrows; ++i) {
        float degrees = (i - (weapon.arrows - 1) * 0.5f) * arrowSpacing;
        combat.arrows.push_back({origin, Vector2Rotate(aim, degrees * DEG2RAD), weapon.damage, weapon.speed});
    }
}

// Sweep the tip over this frame's entire path and take the nearest circle entry.
static bool advanceArrow(Arrow& arrow, float distance, Combat& combat) {
    Enemy* first = nullptr;
    float nearest = distance;
    for (auto& target : combat.enemies) {
        if (target->hp == 0) continue;
        Vector2 delta = Vector2Subtract(target->center, arrow.tip);
        float along = Vector2DotProduct(delta, arrow.direction);
        float side = delta.x * arrow.direction.y - delta.y * arrow.direction.x;
        if (std::abs(side) > target->hitRadius) continue;
        float halfChord = std::sqrt(target->hitRadius * target->hitRadius - side * side);
        if (along + halfChord < 0) continue;
        float entry = std::max(0.0f, along - halfChord);
        if (entry <= nearest) {
            first = target.get();
            nearest = entry;
        }
    }
    if (first) {
        first->takeDamage(arrow.damage);
        return true;
    }
    arrow.tip = Vector2Add(arrow.tip, Vector2Scale(arrow.direction, distance));
    return arrow.tip.x < room.x || arrow.tip.x > room.x + room.width ||
           arrow.tip.y < room.y || arrow.tip.y > room.y + room.height;
}

void Combat::update(float dt, Player& player) {
    slashLeft = std::max(0.0f, slashLeft - dt);
    for (auto& enemy : enemies) {
        enemy->strikeLeft=std::max(0.f,enemy->strikeLeft-dt);
        enemy->flash = std::max(0.0f, enemy->flash - dt);
    }
    for (auto it = arrows.begin(); it != arrows.end();) {
        if (advanceArrow(*it, it->speed * dt, *this)) it = arrows.erase(it);
        else ++it;
    }

    // Hostile shots only collide with the player, never with enemies.
    for (auto it = shots.begin(); it != shots.end();) {
        it->center = Vector2Add(it->center, Vector2Scale(it->direction, it->speed * dt));
        Vector2 p = it->center;
        if (Vector2Distance(p, player.position()) <= radius + shotRadius) {
            player.takeHit(it->damage);
            it = shots.erase(it);
        } else if (p.x < room.x || p.x > room.x + room.width ||
                   p.y < room.y || p.y > room.y + room.height) {
            it = shots.erase(it);
        } else ++it;
    }
    for (auto& enemy : enemies) {
        if (enemy->hp > 0) enemy->update(dt, player, shots);
    }
}
