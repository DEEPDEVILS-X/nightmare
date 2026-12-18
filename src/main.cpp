#include "raylib.h"
#include <cmath>
#include <initializer_list>

namespace {
constexpr int width = 1280;
constexpr int height = 720;
constexpr int eyeY = 290;
constexpr int fontSize = 72;
constexpr double blinkPeriod = 3.5;
constexpr double blinkDuration = 0.32;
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
} // namespace

int main() {
    InitWindow(width, height, "NIGHTMARE");
    SetTargetFPS(60);
    const int titleX = (width - MeasureText("NIGHTMARE", fontSize)) / 2;
    while (!WindowShouldClose()) {
        const float openness = eyeOpenness(GetTime());
        BeginDrawing();
        ClearBackground(background);
        drawEye(openness);
        DrawText("NIGHTMARE", titleX, 422, fontSize, pearl);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
