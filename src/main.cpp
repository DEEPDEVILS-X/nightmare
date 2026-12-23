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

void drawBoss(const Boss& boss) {
    using State = Boss::State;
    Vector2 p = boss.center;
    const Color coral{255, 78, 94, 255};
    bool resting = boss.state == State::AfterDash || boss.state == State::AfterBurst;
    Color rim = boss.flash > 0 ? GOLD : resting ? teal : coral;
    float pupil = 1;
    if (boss.state == State::WarnDash) {
        float progress = 1 - boss.timer / dashWarning;
        float danger = bossRadius + radius;
        Vector2 side{-boss.aim.y * danger, boss.aim.x * danger};
        DrawLineEx(p, boss.destination, danger * 2, Fade(coral, 0.16f + progress * 0.25f));
        for (float sign : {-1.f, 1.f}) {
            Vector2 edge = Vector2Scale(side, sign);
            DrawLineEx(Vector2Add(p, edge), Vector2Add(boss.destination, edge), 2, coral);
        }
        DrawCircleV(boss.destination, danger, Fade(coral, 0.2f));
        for (float d = 70; d < Vector2Distance(p, boss.destination); d += 76) {
            Vector2 tip = Vector2Add(p, Vector2Scale(boss.aim, d));
            Vector2 base = Vector2Subtract(tip, Vector2Scale(boss.aim, 15));
            for (float sign : {-1.f, 1.f})
                DrawLineEx(tip, Vector2Add(base, Vector2Scale(side, sign * 0.2f)), 3, coral);
        }
    } else if (boss.state == State::WarnBurst) {
        pupil = 0.2f + 0.8f * boss.timer / burstWarning;
        for (int i = 0; i < burstCount; ++i) {
            Vector2 dir = Boss::burstDirection(i);
            DrawLineEx(p, Vector2Add(p, Vector2Scale(dir, 190)), 2, Fade(ORANGE, 0.8f));
            DrawCircleLinesV(Vector2Add(p, Vector2Scale(dir, 84)), shotRadius, ORANGE);
        }
    }

    DrawCircleV(p, bossRadius, background);
    DrawCircleLinesV(p, bossRadius, rim);
    DrawCircleLinesV(p, bossRadius - 4, rim);
    for (int i = 0; i < 12; ++i) {
        Vector2 ray = Vector2Rotate({1, 0}, i * PI / 6);
        DrawPoly(Vector2Add(p, Vector2Scale(ray, bossRadius - 2)), 4, 5, 0, rim);
    }
    int x = int(p.x), y = int(p.y);
    DrawEllipse(x, y, 35, 22, rim);
    DrawEllipse(x, y, 32, 19, pearl);
    Vector2 iris = Vector2Add(p, Vector2Scale(boss.aim, 7));
    DrawCircleV(iris, 15, rim);
    DrawEllipse(int(iris.x), int(iris.y), 7 * pupil, 14 * pupil, background);
    DrawCircleV(Vector2Add(iris, {-5, -6}), 3, WHITE);
}

void drawCombat(const Combat& combat) {
    if (combat.slashLeft > 0) {
        float start = combat.slashAngle - swordAngle / 2;
        float end = combat.slashAngle + swordAngle / 2;
        DrawCircleSector(combat.slashOrigin, combat.slashRadius, start, end, 32, Fade(GOLD, 0.32f));
        DrawCircleSectorLines(combat.slashOrigin, combat.slashRadius, start, end, 32, GOLD);
    }
    for (const auto& enemy : combat.enemies) {
        if (enemy->hp == 0) continue;
        if (const auto* boss = dynamic_cast<const Boss*>(enemy.get())) {
            drawBoss(*boss);
            continue;
        }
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

    const RunStats& stats = player.attributes();
    DrawText(TextFormat("HP  %d / %d", player.health(), stats.maxHp), 60, 24, 24, pearl);
    DrawRectangle(60, 58, 200 * player.health() / stats.maxHp, 6, teal);
    centeredText(TextFormat("FLOOR  %d / %d", game.floorNumber, Room::floorCount), 17, 24, pearl);
    centeredText(player.weaponName(), 49, 22, GOLD);
    const float cooldown = player.cooldown();
    const char* label = cooldown > 0 ? TextFormat("ROLL  %.2f s", cooldown) : "ROLL  READY";
    DrawText(label, width - 260, 24, 24, pearl);
    DrawRectangle(width - 260, 58, 200, 6, DARKGRAY);
    DrawRectangle(width - 260, 58, int(200 * (1 - cooldown / stats.rollDelay)), 6, teal);
    if (game.screen == Screen::Battle && floors[game.floorNumber - 1].boss) {
        const Enemy& boss = *game.combat.enemies.front();
        centeredText(TextFormat("THE WATCHER    %d / %d", boss.hp, bossHealth), 666, 20, pearl);
        DrawRectangle(260, 694, 760, 10, DARKGRAY);
        DrawRectangle(260, 694, 760 * boss.hp / bossHealth, 10, Color{255, 78, 94, 255});
    } else if (game.screen == Screen::Battle)
        centeredText("WASD  MOVE      MOUSE  AIM      LMB  ATTACK      Q  SWITCH      RMB  ROLL      ESC  PAUSE", 682, 18, pearl);
}

const char* upgradeLabel(Upgrade choice) {
    switch (choice) {
    case Upgrade::Damage: return TextFormat("BOTH WEAPONS  +%d DMG", damageBonus);
    case Upgrade::Health: return TextFormat("HP AND MAX HP  +%d", healthBonus);
    case Upgrade::Speed: return TextFormat("MOVE SPEED  +%.0f", speedBonus);
    case Upgrade::Reach: return TextFormat("SWORD RANGE  +%.0f", rangeBonus);
    case Upgrade::Spread: return "BOW  +1 ARROW";
    case Upgrade::Roll: return TextFormat("ROLL COOLDOWN  -%.2f s", cooldownReduction);
    }
    return "";
}

const char* resultText(Upgrade choice, const RunStats& stats) {
    switch (choice) {
    case Upgrade::Damage: return TextFormat("Sword %d    Arrow %d", stats.sword, stats.arrow);
    case Upgrade::Health: return TextFormat("HP %d / %d", stats.hp, stats.maxHp);
    case Upgrade::Speed: return TextFormat("%.0f px/s", stats.speed);
    case Upgrade::Reach: return TextFormat("%.0f px", stats.reach);
    case Upgrade::Spread: return TextFormat("%d arrows per shot", stats.arrows);
    case Upgrade::Roll: return TextFormat("%.2f s per roll", stats.rollDelay);
    }
    return "";
}

void drawStats(const RunStats& s) {
    centeredText(TextFormat("SWORD %d   RANGE %.0f      BOW %d x %d      SPEED %.0f      ROLL %.2f s",
                            s.sword, s.reach, s.arrow, s.arrows, s.speed, s.rollDelay), 583, 20, pearl);
}

void drawRewards(const Room& game) {
    centeredText("CHOOSE ONE UPGRADE", 152, 34, pearl);
    for (int i = 0; i < 3; ++i) {
        Upgrade choice = game.offers[i];
        RunStats preview = game.player.attributes();
        preview.apply(choice);
        int y = 224 + i * 104;
        DrawRectangle(212, y, 856, 84, Color{10, 40, 52, 255});
        DrawRectangle(212, y, 5, 84, teal);
        DrawText(TextFormat("[%d]", i + 1), 248, y + 25, 30, GOLD);
        DrawText(upgradeLabel(choice), 342, y + 30, 22, pearl);
        DrawText(resultText(choice, preview), 770, y + 30, 22, teal);
    }
    drawStats(game.player.attributes());
}

void drawOverlay(const Room& game) {
    DrawRectangleRec(room, Fade(background, 0.86f));
    if (game.screen == Screen::Paused) {
        centeredText("PAUSED", 320, 48, pearl);
        centeredText("ESC  TO RESUME", 390, 22, teal);
        drawStats(game.player.attributes());
    } else if (game.screen == Screen::Reward) {
        drawRewards(game);
    } else if (game.screen == Screen::Cleared) {
        Upgrade chosen = game.offers[game.selected];
        centeredText(upgradeLabel(chosen), 153, 30, GOLD);
        centeredText(resultText(chosen, game.player.attributes()), 202, 24, pearl);
        drawStats(game.player.attributes());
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
        centeredText("ENTER  RESTART      T  TITLE", 436, 22, teal);
    }
}

void handleInput(Room& game) {
    if (game.screen == Screen::Reward) {
        if (IsKeyPressed(KEY_ONE)) game.choose(0);
        else if (IsKeyPressed(KEY_TWO)) game.choose(1);
        else if (IsKeyPressed(KEY_THREE)) game.choose(2);
        return;
    }
    if (game.screen == Screen::Cleared) {
        if (IsKeyPressed(KEY_E)) game.nextFloor();
        return;
    }
    if (game.screen == Screen::Title || game.screen == Screen::Defeat || game.screen == Screen::Victory) {
        if (IsKeyPressed(KEY_ENTER)) game.start();
        else if (game.screen != Screen::Title && IsKeyPressed(KEY_T)) game.returnToTitle();
#ifndef NDEBUG
        else if (game.screen == Screen::Title && IsKeyPressed(KEY_F5)) game.testBoss();
#endif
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
#ifndef NDEBUG
            centeredText("F5   BOSS TEST", 604, 18, pearl);
#endif
        } else {
            drawRoom(game);
            if (game.screen != Screen::Battle) drawOverlay(game);
        }
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
