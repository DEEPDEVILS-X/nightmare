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
constexpr OrdinaryEnemyStats ordinary{180, 10, 115, .5f, .85f, .7f, .45f, 1.1f, 200};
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
constexpr int battles[10][6] = {
    {3,4}, {4,5}, {4,5,6}, {5,6}, {5,6,7,6},
    {6,7,8}, {7,8,7,8,9}, {8,9,8,10}, {8,9,10,9,10,11}, {9,10,11,10,11,12}
};
constexpr int guards[10]={0,0,0,2,2,2,0,3,0,3};
constexpr float waveDelay=.75f, leaderDelay=.9f, shooterStagger=.22f;
constexpr float spawnDistance=260, spawnSpacing=110, separationSpeed=85;
constexpr OrdinaryEnemyStats floorStats(int floor,bool shooter) {
    int d=floor-1;
    return {shooter ? 116+12*d : 144+16*d,8+d,112.f+4*d,.50f-.01f*d,.85f-.025f*d,
            .70f-.02f*d,.45f,1.10f-.035f*d,200.f+6*d};
}
struct Volley {
    int count;
    float spacing, speed, warning;
    bool ring=false;
};
struct EliteStats {
    int hp, damage;
    float speed, chaseLimit, windup, recovery;
    Volley first, second;
};
constexpr EliteStats hound{760,13,178,1.5f,.44f,.48f,{5,16,235,.42f},{}};
constexpr EliteStats invertedEye{1080,14,0,0,0,.55f,{7,14,245,.42f},{6,14,245,.42f}};
constexpr EliteStats executioner{1520,16,190,.85f,.44f,.52f,{9,13,255,.48f},{12,0,195,.48f,true}};
constexpr float houndSecondWindup=.42f, eyeTracking=.40f, executionPause=.32f;
constexpr int contractHeal=10;
constexpr float rollExtension=.06f;
constexpr int sacrificeDamage=15, sacrificeCost=15;
constexpr auto spawnPoints=[] {
    std::array<Vector2,20> points{};
    int i=0;
    for (float y:{.16f,.38f,.62f,.84f})
        for (float x:{.15f,.32f,.50f,.68f,.85f}) points[i++]=roomPoint(x,y);
    return points;
}();
constexpr int enemyDamage = ordinary.damage;
constexpr Vector2 bossSpawn = roomPoint(.8f,.2f);
constexpr float bossRadius = 42;
static_assert(insideRoom(playerSpawn, radius) && insideRoom(bossSpawn, bossRadius));
struct BossStats {
    int hp, damage;
    float dashWarning, dashSpeed, afterDash;
};
constexpr BossStats watcher{1600,16,.68f,840,.40f};
constexpr BossStats blindLord{3400,19,.62f,920,.32f};
constexpr int halfHealth=blindLord.hp/2;
constexpr float secondDashWarning=.55f;
struct Ring {
    int count;
    float offset, speed, warning;
};
struct BurstPattern {
    int rounds;
    float recovery;
    Ring rings[3];
};
constexpr BurstPattern watcherBurst{2,.65f,{{12,0,190,.58f},{12,15,190,.42f}}};
constexpr BurstPattern lordBurst{2,.52f,{{16,0,210,.55f},{16,11.25f,210,.42f}}};
constexpr BurstPattern halfBurst{3,.65f,{{20,0,215,.55f},{20,9,185,.42f},{20,0,215,.42f}}};
constexpr float hurtProtection = 0.5f;
constexpr float chaseSpeed = ordinary.chaseSpeed;
constexpr float stopDistance = 60;
constexpr float meleeRange = 88;
constexpr float meleeAngle = 110;
// Default timings for standalone ordinary enemies.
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
