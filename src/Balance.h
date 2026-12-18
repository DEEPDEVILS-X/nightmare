#pragma once
#include "raylib.h"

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
constexpr int targetHealth = 90;
constexpr float targetRadius = 23;
constexpr float respawnTime = 2;
constexpr float hitFlash = 0.14f;
constexpr float swordRange = 90;
constexpr float swordAngle = 100;
constexpr int swordDamage = 30;
constexpr float swordInterval = 0.45f;
constexpr float slashDuration = 0.12f;
constexpr int arrowDamage = 18;
constexpr float arrowSpeed = 600;
constexpr float bowInterval = 0.35f;
constexpr double blinkPeriod = 3.5;
constexpr double blinkDuration = 0.32;
}
