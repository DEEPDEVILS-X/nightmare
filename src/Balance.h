#pragma once
#include "raylib.h"
#include <array>

namespace Balance {
constexpr int width = 1280;
constexpr int height = 720;
constexpr int targetFPS = 60;
constexpr float maxFrameTime = 0.05f;
constexpr Rectangle room{60, 92, width - 120, height - 152};
constexpr float radius = 18;
constexpr int maxHealth = 100;
constexpr float walkSpeed = 220;
constexpr float rollSpeed = 800;
constexpr float rollDuration = 0.18f;
constexpr float rollCooldown = 1.2f;
constexpr int enemyHealth = 90;
constexpr float enemyRadius = 23;
constexpr Vector2 playerSpawn{room.x + room.width / 2, room.y + room.height / 2};
constexpr float entryProtection = 0.75f;
struct Floor {
    int chasers;
    int shooters;
    bool boss = false;
};
constexpr std::array<Floor, 5> floors{{
    {1, 0},
    {1, 1},
    {2, 1},
    {2, 2},
    {0, 0, true}
}};
constexpr std::array<Vector2, 4> spawnPoints{{
    {210, 220}, {1070, 515}, {1070, 220}, {210, 515}
}};
constexpr bool validFloors() {
    for (Floor floor : floors) {
        int count = floor.chasers + floor.shooters;
        if (floor.boss) {
            if (count != 0) return false;
            continue;
        }
        if (floor.chasers < 0 || floor.shooters < 0 || count == 0 ||
            count > static_cast<int>(spawnPoints.size())) return false;
    }
    return true;
}
static_assert(validFloors(), "Each floor needs one spawn point per enemy");
constexpr int enemyDamage = 10;
constexpr Vector2 bossSpawn{1000, 376};
constexpr float bossRadius = 42;
constexpr int bossHealth = 360;
constexpr int bossDamage = 15;
constexpr float dashWarning = 0.8f;
constexpr float dashSpeed = 740;
constexpr float burstWarning = 0.7f;
constexpr int burstCount = 8;
constexpr float burstSpeed = 160;
constexpr float bossRecovery = 1.2f;
constexpr float hurtProtection = 0.5f;
constexpr float chaseSpeed = 115;
constexpr float stopDistance = 60;
constexpr float meleeRange = 88;
constexpr float meleeAngle = 110;
constexpr float windup = 0.5f;
constexpr float meleeRecovery = 0.85f;
constexpr float trackTime = 0.7f;
constexpr float lockTime = 0.45f;
constexpr float shotRecovery = 1.1f;
constexpr float shotSpeed = 200;
constexpr float shotRadius = 7;
constexpr float hitFlash = 0.14f;
constexpr float swordRange = 90;
constexpr float swordAngle = 100;
constexpr int swordDamage = 30;
constexpr float swordInterval = 0.45f;
constexpr float slashDuration = 0.12f;
constexpr int arrowDamage = 18;
constexpr float arrowSpeed = 600;
constexpr float bowInterval = 0.35f;
constexpr int damageBonus = 5;
constexpr int healthBonus = 20;
constexpr float speedBonus = 25;
constexpr float rangeBonus = 20;
constexpr float arrowSpacing = 8; // Degrees between adjacent arrows
constexpr float cooldownReduction = 0.15f;
constexpr float minRollCooldown = 0.6f;
constexpr double blinkPeriod = 3.5;
constexpr double blinkDuration = 0.32;
}
