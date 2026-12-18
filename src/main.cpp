#include "Player.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace {
using namespace Balance;
enum class Screen { Title, Room, Paused };
constexpr int eyeY = 290;
constexpr int fontSize = 72;
constexpr Color background{5, 13, 26, 255};
constexpr Color pearl{198, 244, 235, 255};
constexpr Color teal{33, 184, 175, 255};

// 1 means fully open, 0 means closed.
float eyeOpenness(double seconds) {
    const double phase = std::fmod(seconds, blinkPeriod);
    if (phase >= blinkDuration) return 1.0f;
    return static_cast<float>(std::abs(2.0 * phase / blinkDuration - 1.0));
}

void drawEye(float openness) {
    constexpr int x = width / 2;
    constexpr int radius = 112;
    DrawCircleGradient(x, eyeY, 260, Color{10, 65, 78, 255}, background);
    for (int side : {-1, 1}) {
        DrawLine(x + side * 136, eyeY, x + side * 266, eyeY, teal);
        DrawPoly({float(x + side * 280), float(eyeY)}, 4, 6, 0, pearl);
    }

    // Clip the iris and pupil to the eyelids, one pixel-art column at a time.
    for (int dx = -radius; dx <= radius; dx += 4) {
        const float t = float(dx) / radius;
        const int lid = int(14 * (1 - t * t) * openness) * 4;
        DrawRectangle(x + dx - 2, eyeY - lid - 2, 4, 2 * lid + 4, teal);
        if (lid == 0) continue;
        DrawRectangle(x + dx - 2, eyeY - lid, 4, 2 * lid, pearl);
        if (std::abs(dx) < 44) {
            const int iris = int(std::sqrt(44 * 44 - dx * dx));
            const int visible = (iris < lid) ? iris : lid;
            DrawRectangle(x + dx - 2, eyeY - visible, 4, 2 * visible, teal);
            if (std::abs(dx) <= 8) {
                DrawRectangle(x + dx - 2, eyeY - visible, 4, 2 * visible, background);
            }
        }
    }
}
void centeredText(const char* text, int y, int size, Color color) {
    DrawText(text, (width - MeasureText(text, size)) / 2, y, size, color);
}

void drawPlayer(const Player& player) {
    const Vector2 p = player.position();
    const Vector2 aim = player.facing();
    const Color glow = player.isInvincible() ? GOLD : teal;
    DrawCircleV(p, radius, glow);
    DrawCircleV(p, radius - 3, background);
    DrawEllipse(int(p.x), int(p.y), 11, 7, pearl);
    DrawCircleV(Vector2Add(p, Vector2Scale(aim, 4)), 4, background);
    DrawLineEx(Vector2Add(p, Vector2Scale(aim, radius)),
               Vector2Add(p, Vector2Scale(aim, radius + 14)), 4, glow);
}

void drawCombat(const Combat& combat) {
    if (combat.slashLeft > 0) {
        float start = combat.slashAngle - swordAngle / 2;
        float end = combat.slashAngle + swordAngle / 2;
        DrawCircleSector(combat.slashOrigin, swordRange, start, end, 32, Fade(GOLD, 0.32f));
        DrawCircleSectorLines(combat.slashOrigin, swordRange, start, end, 32, GOLD);
    }
    for (const Target& target : combat.targets) {
        int x = int(target.center.x), y = int(target.center.y);
        if (target.hp == 0) {
            DrawCircleLines(x, y, targetRadius, target.flash > 0 ? GOLD : DARKGRAY);
            DrawText(TextFormat("%.1f", target.respawn), x - 14, y - 9, 18, pearl);
            continue;
        }
        Color ring = target.flash > 0 ? GOLD : Color{247, 119, 98, 255};
        DrawCircleV(target.center, targetRadius, ring);
        DrawCircleV(target.center, targetRadius - 5, background);
        DrawCircleV(target.center, 10, ring);
        DrawRectangle(x - 36, y - 36, 72, 5, DARKGRAY);
        DrawRectangle(x - 36, y - 36, 72 * target.hp / targetHealth, 5, ring);
        const char* hp = TextFormat("%d / %d", target.hp, targetHealth);
        DrawText(hp, x - MeasureText(hp, 18) / 2, y - 60, 18, pearl);
    }
    for (const Arrow& arrow : combat.arrows) {
        Vector2 base = Vector2Subtract(arrow.tip, Vector2Scale(arrow.direction, 10));
        Vector2 side{-arrow.direction.y * 5, arrow.direction.x * 5};
        DrawLineEx(Vector2Subtract(arrow.tip, Vector2Scale(arrow.direction, 27)), base, 3, pearl);
        DrawTriangle(arrow.tip, Vector2Subtract(base, side), Vector2Add(base, side), GOLD);
    }
}

void drawRoom(const Player& player, const Combat& combat) {
    DrawRectangleRec(room, Color{10, 32, 46, 255});
    DrawRectangleLinesEx(room, 2, teal);
    BeginScissorMode(int(room.x), int(room.y), int(room.width), int(room.height));
    drawCombat(combat);
    drawPlayer(player);
    EndScissorMode();

    DrawText(TextFormat("HP  %d / %d", player.health(), maxHealth), 60, 24, 24, pearl);
    DrawRectangle(60, 58, 200 * player.health() / maxHealth, 6, teal);
    centeredText("FLOOR  01", 17, 24, pearl);
    centeredText(player.weaponName(), 49, 22, GOLD);
    const float cooldown = player.cooldown();
    const char* label = cooldown > 0 ? TextFormat("ROLL  %.2f s", cooldown) : "ROLL  READY";
    DrawText(label, width - 260, 24, 24, pearl);
    DrawRectangle(width - 260, 58, 200, 6, DARKGRAY);
    DrawRectangle(width - 260, 58, int(200 * (1 - cooldown / rollCooldown)), 6, teal);
    centeredText("WASD  MOVE      MOUSE  AIM      LMB  ATTACK      Q  SWITCH      RMB  ROLL      ESC  PAUSE", 682, 18, pearl);
}

void updateRoom(Player& player, Combat& combat) {
    Vector2 movement{};
    if (IsKeyDown(KEY_W)) movement.y -= 1;
    if (IsKeyDown(KEY_S)) movement.y += 1;
    if (IsKeyDown(KEY_A)) movement.x -= 1;
    if (IsKeyDown(KEY_D)) movement.x += 1;
    const float dt = std::clamp(GetFrameTime(), 0.0f, maxFrameTime);
    combat.update(dt);
    player.update(dt, movement, GetMousePosition(), IsMouseButtonPressed(MOUSE_BUTTON_RIGHT));
    if (IsKeyPressed(KEY_Q)) player.switchWeapon();
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) player.attack(combat);
}
} // namespace

int main() {
    InitWindow(width, height, "NIGHTMARE");
    SetExitKey(KEY_NULL);
    SetTargetFPS(targetFPS);
    Screen screen = Screen::Title;
    Player player;
    Combat combat;
    while (!WindowShouldClose()) {
        if (screen == Screen::Title) {
            if (IsKeyPressed(KEY_ENTER)) screen = Screen::Room;
        } else if (IsKeyPressed(KEY_ESCAPE)) {
            screen = screen == Screen::Room ? Screen::Paused : Screen::Room;
        } else if (screen == Screen::Room) {
            updateRoom(player, combat);
        }

        BeginDrawing();
        ClearBackground(background);
        if (screen == Screen::Title) {
            drawEye(eyeOpenness(GetTime()));
            centeredText("NIGHTMARE", 422, fontSize, pearl);
            centeredText("PRESS ENTER", 548, 24, teal);
        } else {
            drawRoom(player, combat);
            if (screen == Screen::Paused) {
                DrawRectangleRec(room, Fade(background, 0.8f));
                centeredText("PAUSED", 320, 48, pearl);
                centeredText("ESC  TO RESUME", 390, 22, teal);
            }
        }
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
