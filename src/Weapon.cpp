#include "Weapon.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

using namespace Balance;

void Target::takeDamage(int damage) {
    if (hp == 0) return;
    hp = std::max(0, hp - damage);
    flash = hitFlash;
    if (hp == 0) respawn = respawnTime;
}

void Weapon::tick(float dt) {
    cooldown = std::max(0.0f, cooldown - dt);
    if (cooldown < 0.000001f) cooldown = 0;
}

void Sword::attack(Vector2 origin, Vector2 aim, Combat& combat) {
    if (cooldown > 0) return;
    cooldown = swordInterval;
    combat.slashOrigin = origin;
    combat.slashAngle = std::atan2(aim.y, aim.x) * RAD2DEG;
    combat.slashLeft = slashDuration;

    // Only test the target centers once, at the instant of the swing.
    for (Target& target : combat.targets) {
        Vector2 offset = Vector2Subtract(target.center, origin);
        float distance = Vector2Length(offset);
        if (distance <= swordRange &&
            Vector2DotProduct(aim, offset) >= distance * std::cos(swordAngle * 0.5f * DEG2RAD)) {
            target.takeDamage(swordDamage);
        }
    }
}

void Bow::attack(Vector2 origin, Vector2 aim, Combat& combat) {
    if (cooldown > 0) return;
    cooldown = bowInterval;
    combat.arrows.push_back({origin, aim});
}

// Sweep the tip over this frame's entire path and take the nearest circle entry.
static bool advanceArrow(Arrow& arrow, float distance, std::array<Target, 2>& targets) {
    Target* first = nullptr;
    float nearest = distance;
    for (Target& target : targets) {
        if (target.hp == 0) continue;
        Vector2 delta = Vector2Subtract(target.center, arrow.tip);
        float along = Vector2DotProduct(delta, arrow.direction);
        float side = delta.x * arrow.direction.y - delta.y * arrow.direction.x;
        if (std::abs(side) > targetRadius) continue;
        float halfChord = std::sqrt(targetRadius * targetRadius - side * side);
        if (along + halfChord < 0) continue;
        float entry = std::max(0.0f, along - halfChord);
        if (entry <= nearest) {
            first = &target;
            nearest = entry;
        }
    }
    if (first) {
        first->takeDamage(arrowDamage);
        return true;
    }
    arrow.tip = Vector2Add(arrow.tip, Vector2Scale(arrow.direction, distance));
    return arrow.tip.x < room.x || arrow.tip.x > room.x + room.width ||
           arrow.tip.y < room.y || arrow.tip.y > room.y + room.height;
}

void Combat::update(float dt) {
    slashLeft = std::max(0.0f, slashLeft - dt);
    for (Target& target : targets) {
        target.flash = std::max(0.0f, target.flash - dt);
        if (target.hp == 0) {
            target.respawn -= dt;
            if (target.respawn <= 0.00001f) target = Target{target.center};
        }
    }
    for (auto it = arrows.begin(); it != arrows.end();) {
        if (advanceArrow(*it, arrowSpeed * dt, targets)) it = arrows.erase(it);
        else ++it;
    }
}
