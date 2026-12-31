#pragma once
#include "raylib.h"
#include <array>
#include <algorithm>

namespace Balance {
constexpr int width = 1280;
constexpr int height = 720;
constexpr int targetFPS = 60;
constexpr float maxFrameTime = 0.05f;
// Combat uses world units. Only Layout projects them onto the canvas.
constexpr Rectangle room{0, 0, 1120, 840};
constexpr Vector2 roomPoint(float u, float v) {
    return {room.x + u * room.width, room.y + v * room.height};
}
constexpr bool insideRoom(Vector2 p, float r) {
    return p.x >= room.x + r && p.x <= room.x + room.width - r &&
           p.y >= room.y + r && p.y <= room.y + room.height - r;
}
inline Vector2 clampCenter(Vector2 p, float r) {
    return {std::clamp(p.x, room.x + r, room.x + room.width - r),
            std::clamp(p.y, room.y + r, room.y + room.height - r)};
}
constexpr float radius = 18;
constexpr int maxHealth = 100;
constexpr float walkSpeed = 220;
constexpr float rollSpeed = 800;
constexpr float rollDuration = 0.18f;
constexpr float rollCooldown = 1.2f;
struct OrdinaryEnemyStats {
    int hp, damage;
    float chaseSpeed, windup, meleeRecovery;
    float trackTime, lockTime, shotRecovery, shotSpeed;
};
constexpr OrdinaryEnemyStats ordinary{90, 10, 115, .5f, .85f, .7f, .45f, 1.1f, 200};
constexpr float enemyRadius = 23;
constexpr Vector2 playerSpawn = roomPoint(0.5f, 0.5f);
constexpr float entryProtection = 0.75f;
constexpr float doorHalfWidth = 42;
constexpr float doorReach = 48;
constexpr float entryInset = 60;
constexpr float gateOpenTime = .6f;
constexpr float gateHoldTime = .25f;
constexpr float objectReach = 52;
// Ordinary encounters in room ID order, skipping all other room types.
struct Encounter { int chasers, shooters; };
constexpr Encounter battles[10][6] = {
    {{1,0},{1,1}},
    {{1,1},{2,0}},
    {{2,0},{1,1},{2,1}},
    {{1,1},{2,1}},
    {{2,0},{2,1},{1,2},{1,1}},
    {{2,1},{1,2},{2,2}},
    {{2,0},{1,2},{2,1},{2,2},{1,1}},
    {{1,2},{2,1},{2,2},{2,0}},
    {{2,1},{2,2},{1,2},{2,2},{1,1},{3,1}},
    {{2,2},{1,2},{2,1},{2,2},{3,1},{2,2}}
};
struct EliteStats { int hp, damage; };
constexpr EliteStats hound{240,12}, invertedEye{300,13}, executioner{420,15};
constexpr float secondWindup=.55f;
constexpr float fanSpacing=18;
constexpr float executionPause=1;
constexpr float executionChase=1;
constexpr int contractHeal=10;
constexpr float rollExtension=.06f;
constexpr int sacrificeDamage=15, sacrificeCost=15;
constexpr std::array<Vector2, 4> spawnPoints{{
    roomPoint(0.20f, 0.20f), roomPoint(0.80f, 0.80f),
    roomPoint(0.80f, 0.20f), roomPoint(0.20f, 0.80f)
}};
constexpr int enemyDamage = ordinary.damage;
constexpr Vector2 bossSpawn = spawnPoints[2];
constexpr float bossRadius = 42;
static_assert(insideRoom(playerSpawn, radius) && insideRoom(bossSpawn, bossRadius));
constexpr int bossHealth = 360;
constexpr int finalBossHealth = 680;
constexpr int bossDamage = 15;
constexpr float dashWarning = 0.8f;
constexpr float dashSpeed = 740;
constexpr float burstWarning = 0.7f;
constexpr int burstCount = 8;
constexpr float burstSpeed = 160;
constexpr float bossRecovery = 1.2f;
constexpr float hurtProtection = 0.5f;
constexpr float chaseSpeed = ordinary.chaseSpeed;
constexpr float stopDistance = 60;
constexpr float meleeRange = 88;
constexpr float meleeAngle = 110;
// V1 elites share these timings with ordinary enemies.
constexpr float windup = ordinary.windup;
constexpr float meleeRecovery = ordinary.meleeRecovery;
constexpr float trackTime = ordinary.trackTime;
constexpr float lockTime = ordinary.lockTime;
constexpr float shotRecovery = ordinary.shotRecovery;
constexpr float shotRadius = 7;
constexpr float hitFlash = 0.14f;
constexpr float slashDuration = 0.12f;
constexpr int startingPotions = 1;
constexpr int potionHeal = 35;
constexpr int whetstoneDamage = 4;
constexpr int frenzyDamage = 10;
constexpr int frenzyDuration = 2;
constexpr int heartHeal = 25;
constexpr int crystalHealth = 5;
constexpr int normalXP = 10;
constexpr int eliteXP = 30;
constexpr int bossXP = 100;
constexpr int firstLevelXP = 40;
constexpr int extraXPPerLevel = 10;
constexpr int damageBonus = 4;
constexpr int healthBonus = 18;
constexpr float speedBonus = 16;
constexpr float rangeBonus = 14;
constexpr float recoveryRate = .20f;
constexpr float attackRate = .15f;
constexpr double passivePeriod=5;
constexpr int soulDamage=24;
constexpr float soulSpeed=520, soulTurn=540, soulLifetime=3;
constexpr int bellBaseDamage=38, bellDamageStep=24, bellBaseRadius=175, bellRadiusStep=18;
constexpr int mirrorBase=150, mirrorStep=75;
constexpr double extraArrowRatio = .55;
constexpr double blinkPeriod = 3.5;
constexpr double blinkDuration = 0.32;
}
