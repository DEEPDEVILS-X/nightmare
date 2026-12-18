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
constexpr double blinkPeriod = 3.5;
constexpr double blinkDuration = 0.32;
}
