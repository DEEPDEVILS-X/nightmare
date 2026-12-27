#include "Viewport.h"
#include "WindowFit.h"
#include "Room.h"
#include <cmath>
#include <cstdio>

namespace {
int passed = 0;
int failed = 0;

void check(bool ok, const char* name) {
    if (ok) ++passed;
    else {
        std::fprintf(stderr, "FAIL %s\n", name);
        ++failed;
    }
}

bool near(float a, float b) { return std::abs(a - b) < 0.001f; }

void checkMapping(int w, int h, float scale, float left, float top, const char* name) {
    Viewport view(w, h);
    auto center = view.toCanvas({w / 2.f, h / 2.f});
    bool ok = near(view.scale, scale) && near(view.content.x, left) && near(view.content.y, top)
              && center && near(center->x, 640) && near(center->y, 360);
    for (Vector2 point : {Vector2{0,0}, Vector2{1279,0}, Vector2{0,719}, Vector2{1279,719},
                          Balance::playerSpawn, Vector2{312.25f, 617.5f}}) {
        auto result = view.toCanvas(view.toWindow(point));
        ok = ok && result && near(result->x, point.x) && near(result->y, point.y);
    }
    for (float u : {0.f,.25f,.5f,.75f,1.f}) {
        for (float v : {0.f,.25f,.5f,.75f,1.f}) {
            Vector2 world = Balance::roomPoint(u,v);
            Vector2 pixel = GetWorldToScreen2D(world, Layout::camera);
            auto result = view.toWorld(view.toWindow(pixel));
            ok = ok && near(pixel.x,264+800*u) && near(pixel.y,76+600*v)
                    && result && near(result->x,world.x) && near(result->y,world.y);
        }
    }
    check(ok, name);
}
}

int main() {
    checkMapping(1920, 1080, 1.5f, 0, 0, "16:9");
    checkMapping(1600, 1000, 1.25f, 0, 50, "16:10");
    checkMapping(2560, 1080, 1.5f, 320, 0, "ultrawide");
    checkMapping(320, 240, 0.25f, 0, 30, "small");
    checkMapping(901, 720, 901.f/1280, 0, (720 - 901*9.f/16)/2, "fractional offset");
    Viewport tall(1600, 1000), wide(2560, 1080);
    check(!tall.toCanvas({800,49}) && !tall.toCanvas({800,950}) &&
          tall.toCanvas({800,50}) && tall.toCanvas({800,949}), "horizontal bars");
    check(!wide.toCanvas({319,540}) && !wide.toCanvas({2240,540}) &&
          wide.toCanvas({320,540}) && wide.toCanvas({2239,540}), "vertical bars");
    check(!Viewport(0,720).toCanvas({0,0}) && !Viewport(1280,0).toCanvas({0,0}) &&
          !Viewport(0,0).toCanvas({0,0}), "zero dimensions");
    auto spawn = tall.toWindow(Layout::center);
    check(near(spawn.x,830) && near(spawn.y,520), "room center differs from canvas center");

    check(!Viewport(0,0).toWorld({0,0}) && !wide.toWorld({319,540}), "world excludes bars");
    auto target=tall.toWorld({1080,645});
    Player aiming;
    aiming.update(0,{},target.value_or(Vector2{}),false);
    check(target && near(aiming.facing().x,2/std::sqrt(5.f)) &&
          near(aiming.facing().y,1/std::sqrt(5.f)), "aim at projected offset");
    auto win = fitWindow({-1920,40,1920,1040}, 16, 39, 16.0/9, true);
    check(win.width == 1716 && win.height == 995 && win.x == -1818 && win.y == 62,
          "92 percent and monitor offset");
    win = fitWindow({0,0,1280,720}, 32, 88, 16.0/9, true);
    check(win.height == 720 && win.y == 0 && win.width <= 1280, "large window frame");
    win = fitWindow({0,0,1920,1080}, 16, 39, 16.0/9, false);
    check(win.width == 1648 && win.height == 957, "85 percent fallback");

    Room game(42);
    game.start();
    game.update(0.01f, {}, {560,200}, false, false, false);
    auto mouse = tall.toWorld({800,20});
    game.update(0.05f, {1,0}, mouse.value_or(Vector2{}), true, true, true, mouse.has_value());
    check(game.player.usingBow() && !game.player.rolling() && game.combat.arrows.empty() &&
          near(game.player.position().x,571) && near(game.player.facing().y,-1),
          "bars keep aim and keyboard but block mouse actions");
    game.update(0.01f, {}, {850,420}, false, false, true);
    check(game.combat.arrows.size()==1 && near(game.combat.arrows.front().direction.x,1),
          "resume aim and attack");
    game.update(0.01f, {}, {850,420}, true, false, false);
    float remaining = game.player.cooldown();
    game.update(0.01f, {}, {}, false, false, false, false);
    check(game.player.rolling() && game.player.cooldown() < remaining, "roll timer continues");
    std::printf("%d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
