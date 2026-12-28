#pragma once
#include "raylib.h"
#include "WeaponData.h"

namespace Art {
void carvedHood(int x, int y, int side);
void hunter(Vector2 center, Vector2 aim, Vector2 blade, Vector2 roll, WeaponId id, bool hit,
            float time, float stride);
}
