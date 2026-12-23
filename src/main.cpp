#include "Room.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace {
using namespace Balance;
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
    const Color glow = player.rolling() ? GOLD : player.isInvincible() ? WHITE : teal;
    if (player.isInvincible()) DrawCircleLinesV(p, radius + 6, glow);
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
    for (const auto& enemy : combat.enemies) {
        if (enemy->hp == 0) continue;
        Vector2 p = enemy->center;
        float angle = std::atan2(enemy->aim.y, enemy->aim.x) * RAD2DEG;
        if (enemy->phase == Phase::Windup) {
            float start = angle - meleeAngle / 2;
            float end = angle + meleeAngle / 2;
            DrawCircleSector(p, meleeRange, start, end, 32, Fade(RED, 0.38f));
            DrawCircleSectorLines(p, meleeRange, start, end, 32, RED);
        }
        if (enemy->phase == Phase::Track || enemy->phase == Phase::Locked) {
            bool locked = enemy->phase == Phase::Locked;
            Vector2 end = Vector2Add(p, Vector2Scale(enemy->aim, width + height));
            DrawLineEx(p, end, locked ? 4 : 1, locked ? RED : ORANGE);
        }
        Color color = enemy->ranged ? VIOLET : Color{247, 119, 98, 255};
        if (enemy->flash > 0) color = GOLD;
        DrawPoly(p, enemy->ranged ? 4 : 6, enemyRadius, angle, color);
        DrawCircleV(p, 13, background);
        DrawCircleV(Vector2Add(p, Vector2Scale(enemy->aim, 7)), 5, color);
        int x = int(p.x), y = int(p.y) - 36;
        if (y < room.y + 20) y = int(p.y) + 52;
        DrawRectangle(x - 36, y, 72, 5, DARKGRAY);
        DrawRectangle(x - 36, y, 72 * enemy->hp / enemyHealth, 5, color);
        const char* hp = TextFormat("%d / %d", enemy->hp, enemyHealth);
        DrawText(hp, x - MeasureText(hp, 16) / 2, y - 19, 16, pearl);
    }
    for (const Arrow& arrow : combat.arrows) {
        Vector2 base = Vector2Subtract(arrow.tip, Vector2Scale(arrow.direction, 10));
        Vector2 side{-arrow.direction.y * 5, arrow.direction.x * 5};
        DrawLineEx(Vector2Subtract(arrow.tip, Vector2Scale(arrow.direction, 27)), base, 3, pearl);
        DrawTriangle(arrow.tip, Vector2Subtract(base, side), Vector2Add(base, side), GOLD);
    }
    for (const Shot& shot : combat.shots) {
        DrawCircleV(shot.center, shotRadius + 4, Fade(RED, 0.35f));
        DrawCircleV(shot.center, shotRadius, RED);
        DrawCircleV(shot.center, 3, WHITE);
    }
}

void drawRoom(const Room& game) {
    const Player& player = game.player;
    DrawRectangleRec(room, Color{10, 32, 46, 255});
    DrawRectangleLinesEx(room, 2, teal);
    BeginScissorMode(int(room.x), int(room.y), int(room.width), int(room.height));
    drawCombat(game.combat);
    drawPlayer(player);
    EndScissorMode();

    DrawText(TextFormat("HP  %d / %d", player.health(), maxHealth), 60, 24, 24, pearl);
    DrawRectangle(60, 58, 200 * player.health() / maxHealth, 6, teal);
    centeredText(TextFormat("FLOOR  %d / %d", game.floorNumber, Room::floorCount), 17, 24, pearl);
    centeredText(player.weaponName(), 49, 22, GOLD);
    const float cooldown = player.cooldown();
    const char* label = cooldown > 0 ? TextFormat("ROLL  %.2f s", cooldown) : "ROLL  READY";
    DrawText(label, width - 260, 24, 24, pearl);
    DrawRectangle(width - 260, 58, 200, 6, DARKGRAY);
    DrawRectangle(width - 260, 58, int(200 * (1 - cooldown / rollCooldown)), 6, teal);
    if (game.screen == Screen::Battle)
        centeredText("WASD  MOVE      MOUSE  AIM      LMB  ATTACK      Q  SWITCH      RMB  ROLL      ESC  PAUSE", 682, 18, pearl);
}

void drawOverlay(const Room& game) {
    DrawRectangleRec(room, Fade(background, 0.86f));
    if (game.screen == Screen::Paused) {
        centeredText("PAUSED", 320, 48, pearl);
        centeredText("ESC  TO RESUME", 390, 22, teal);
    } else if (game.screen == Screen::Cleared) {
        centeredText("FLOOR CLEARED", 190, 36, pearl);
        const int x = width / 2;
        DrawCircleGradient(x, 370, 150, Fade(teal, 0.45f), Fade(teal, 0));
        DrawCircle(x, 330, 60, teal);
        DrawRectangle(x - 60, 330, 120, 124, teal);
        DrawCircle(x, 330, 53, background);
        DrawRectangle(x - 53, 330, 106, 124, background);
        DrawEllipse(x, 331, 26, 12, pearl);
        DrawEllipse(x, 331, 4, 11, background);
        for (int i = 0; i < 5; ++i) {
            int half = 16 + i * 10;
            DrawRectangle(x - half, 387 + i * 16, half * 2, 4, teal);
        }
        centeredText(TextFormat("[ E ]   ENTER FLOOR %d", game.floorNumber + 1), 510, 26, GOLD);
    } else {
        bool lost = game.screen == Screen::Defeat;
        centeredText(lost ? "DEFEAT" : "VICTORY", 275, 52, lost ? RED : GOLD);
        centeredText(TextFormat("FLOOR  %d / %d      KILLS  %d", game.floorNumber, Room::floorCount, game.kills),
                     362, 26, pearl);
        centeredText("ENTER  TO RESTART", 436, 22, teal);
    }
}

void handleInput(Room& game) {
    if (game.screen == Screen::Cleared) {
        if (IsKeyPressed(KEY_E)) game.nextFloor();
        return;
    }
    if (game.screen == Screen::Title || game.screen == Screen::Defeat || game.screen == Screen::Victory) {
        if (IsKeyPressed(KEY_ENTER)) game.start();
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        game.pauseOrResume();
        return;
    }
    Vector2 movement{};
    if (IsKeyDown(KEY_W)) movement.y -= 1;
    if (IsKeyDown(KEY_S)) movement.y += 1;
    if (IsKeyDown(KEY_A)) movement.x -= 1;
    if (IsKeyDown(KEY_D)) movement.x += 1;
    game.update(GetFrameTime(), movement, GetMousePosition(), IsMouseButtonPressed(MOUSE_BUTTON_RIGHT),
                IsKeyPressed(KEY_Q), IsMouseButtonDown(MOUSE_BUTTON_LEFT));
}
} // namespace

int main() {
    InitWindow(width, height, "NIGHTMARE");
    SetExitKey(KEY_NULL);
    SetTargetFPS(targetFPS);
    Room game;
    while (!WindowShouldClose()) {
        handleInput(game);

        BeginDrawing();
        ClearBackground(background);
        if (game.screen == Screen::Title) {
            drawEye(eyeOpenness(GetTime()));
            centeredText("NIGHTMARE", 422, fontSize, pearl);
            centeredText("PRESS ENTER", 548, 24, teal);
        } else {
            drawRoom(game);
            if (game.screen != Screen::Battle) drawOverlay(game);
        }
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
