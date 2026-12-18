#include "Player.h"
#include "raymath.h"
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

void drawRoom(const Player& player) {
    DrawRectangleRec(room, Color{10, 32, 46, 255});
    DrawRectangleLinesEx(room, 2, teal);
    drawPlayer(player);

    DrawText(TextFormat("HP  %d / %d", player.health(), maxHealth), 60, 24, 24, pearl);
    DrawRectangle(60, 58, 200 * player.health() / maxHealth, 6, teal);
    centeredText("FLOOR  01", 32, 28, pearl);
    const float cooldown = player.cooldown();
    const char* label = cooldown > 0 ? TextFormat("ROLL  %.2f s", cooldown) : "ROLL  READY";
    DrawText(label, width - 260, 24, 24, pearl);
    DrawRectangle(width - 260, 58, 200, 6, DARKGRAY);
    DrawRectangle(width - 260, 58, int(200 * (1 - cooldown / rollCooldown)), 6, teal);
    centeredText("WASD  MOVE       MOUSE  AIM       RIGHT CLICK  ROLL       ESC  PAUSE", 682, 18, pearl);
}

void updateRoom(Player& player) {
    Vector2 movement{};
    if (IsKeyDown(KEY_W)) movement.y -= 1;
    if (IsKeyDown(KEY_S)) movement.y += 1;
    if (IsKeyDown(KEY_A)) movement.x -= 1;
    if (IsKeyDown(KEY_D)) movement.x += 1;
    player.update(GetFrameTime(), movement, GetMousePosition(), IsMouseButtonPressed(MOUSE_BUTTON_RIGHT));
}
} // namespace

int main() {
    InitWindow(width, height, "NIGHTMARE");
    SetExitKey(KEY_NULL);
    SetTargetFPS(targetFPS);
    Screen screen = Screen::Title;
    Player player;
    while (!WindowShouldClose()) {
        if (screen == Screen::Title) {
            if (IsKeyPressed(KEY_ENTER)) screen = Screen::Room;
        } else if (IsKeyPressed(KEY_ESCAPE)) {
            screen = screen == Screen::Room ? Screen::Paused : Screen::Room;
        } else if (screen == Screen::Room) {
            updateRoom(player);
        }

        BeginDrawing();
        ClearBackground(background);
        if (screen == Screen::Title) {
            drawEye(eyeOpenness(GetTime()));
            centeredText("NIGHTMARE", 422, fontSize, pearl);
            centeredText("PRESS ENTER", 548, 24, teal);
        } else {
            drawRoom(player);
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
