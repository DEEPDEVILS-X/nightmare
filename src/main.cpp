#include "Room.h"
#include "PixelArt.h"
#include "Hunter.h"
#include "EnemyArt.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace {
using namespace Balance;
using namespace Art;
constexpr int eyeY = 290;
constexpr int fontSize = 72;
constexpr Color background{5, 13, 26, 255};
constexpr Color pearl = bone;
constexpr Color teal{62, 212, 193, 255};

// Presentation only. Read the result of the frame without changing room state.
struct Visuals {
    float hurt = 0;
    float open = 1;
    float time = 0;
    float stride = 0;
    struct Fragment { Vector2 pos{}; float life = 0; };
    std::array<Fragment,3> trail{};
    void updateTrail(const Player& player, Vector2 previous, float dt) {
        if (!player.rolling()) {
            trail = {};
            return;
        }
        for (auto& f : trail) f.life = std::max(0.f, f.life-dt);
        // Sample actual, wall-clamped movement, including the first roll frame.
        if (Vector2Distance(previous,player.position()) < 0.01f) return;
        if (trail[0].life > 0 && Vector2Distance(previous,trail[0].pos) < 20) return;
        trail[2]=trail[1];
        trail[1]=trail[0];
        trail[0]={previous,0.16f};
    }
    int look() const { return int(4 * std::sin(time * 1.7f)); }
    void update(const Room& game, int oldHp, Vector2 previous, float dt) {
        if (game.screen == Screen::Paused) return;
        if (game.screen == Screen::Battle) updateTrail(game.player,previous,dt);
        else trail = {};
        float distance = Vector2Distance(previous, game.player.position());
        if (game.screen == Screen::Battle && !game.player.rolling() &&
            distance > 0 && distance <= game.player.attributes().speed*dt + 0.01f)
            stride = std::fmod(stride + distance, 64.f);
        else stride = 0;
        time += dt;
        hurt = std::max(0.f, hurt - dt);
        if (game.screen == Screen::Battle && game.player.health() < oldHp) hurt = hitFlash;
        bool closing = game.screen == Screen::Reward || game.screen == Screen::Cleared ||
                       game.screen == Screen::Victory;
        open = closing ? std::max(0.f, open - dt * 2.5f) : 1.f;
    }
};
Visuals visuals;

// 1 means fully open, 0 means closed.
float eyeOpenness(double seconds) {
    const double phase = std::fmod(seconds, blinkPeriod);
    if (phase >= blinkDuration) return 1.0f;
    return static_cast<float>(std::abs(2.0 * phase / blinkDuration - 1.0));
}

void drawEye(float openness) {
    constexpr int x = width / 2;
    DrawCircleGradient(x, eyeY, 340, Color{10, 65, 78, 255}, background);
    for (int side : {-1, 1}) {
        // Stepped silhouettes of drowned columns and curling fronds.
        for (int n=0; n<4; ++n) {
            int cx=x+side*(350+82*n);
            int top=360-80*n+(n%2)*50;
            for (int y=top; y<height; y+=50) {
                DrawRectangle(cx-27,y,54,47,deep);
                DrawRectangle(cx-21,y,4,47,Color{16,35,51,255});
            }
            DrawRectangle(cx-36,top-6,72,16,stone);
            for (int i=0;i<12;++i)
                DrawRectangle(cx-33+i*6,top-12-(i%5)*6,6,12+(i%5)*6,deep);
        }
        for (int n=0;n<6;++n) {
            int length=34+n*10;
            for (int i=0;i<length;++i) {
                int bend=int(8*std::sin(i*0.13+n)*i/length);
                int tx=x+side*(308+54*n+bend*6);
                int thick=6*(1+(length-i)/9);
                DrawRectangle(tx-thick/2,height-6*(i+1),thick,6,ink);
                if (i%4==0) DrawRectangle(tx-thick/2, height-6*(i+1),6,6,stone);
            }
        }
        for (int i=0;i<12;++i) {
            int d=132+i*14;
            DrawRectangle(x+side*d-4,eyeY-2,8,4,teal);
            int rise=(12-i)*6;
            DrawRectangle(x+side*d-5,eyeY-rise,10,4,stone);
            DrawRectangle(x+side*d-5,eyeY+rise,10,4,stone);
        }
        DrawPoly({float(x+side*306),float(eyeY)},4,10,0,bone);
    }
    for (int i=-6;i<=6;++i) {
        int h=18+(6-std::abs(i))*6;
        int y=eyeY-66+std::abs(i)*5;
        DrawRectangle(x+i*16-2,y-h,4,h,teal);
        DrawPoly({float(x+i*16),float(y-h)},4,5,0,mint);
    }
    eye(x,eyeY,9,openness,visuals.look(),1,teal,bone);
}
void centeredText(const char* text, int y, int size, Color color) {
    DrawText(text, (width - MeasureText(text, size)) / 2, y, size, color);
}

// The cut travels from high to low on either side. Damage is already resolved.
float bladeAngle(const Combat& combat) {
    float progress=std::min(1.f,(1-combat.slashLeft/slashDuration)/0.82f);
    float side=std::cos(combat.slashAngle*DEG2RAD)<0 ? -1.f : 1.f;
    return combat.slashAngle+side*(progress-0.5f)*swordAngle;
}

void drawPlayer(const Player& player, const Combat& combat) {
    Vector2 p = player.position();
    Vector2 aim = player.facing();
    if (player.isInvincible())
        DrawRing(p, radius+5, radius+8, 0, 360, 32, player.rolling() ? mint : WHITE);
    Vector2 blade=aim;
    if (!player.usingBow() && combat.slashLeft>0)
        blade=Vector2Rotate({1,0},bladeAngle(combat)*DEG2RAD);
    hunter(p, aim, blade, player.rolling() ? player.rollHeading() : Vector2{},
           player.usingBow(), visuals.hurt > 0, visuals.time, visuals.stride);
}

void drawBoss(const Boss& boss) {
    using State = Boss::State;
    Vector2 p = boss.center;
    if (boss.state == State::WarnDash) {
        float danger = bossRadius + radius;
        Vector2 side{-boss.aim.y * danger, boss.aim.x * danger};
        float angle = std::atan2(boss.aim.y,boss.aim.x)*RAD2DEG;
        for (float sign : {-1.f, 1.f}) {
            Vector2 edge = Vector2Scale(side, sign);
            DrawLineEx(Vector2Add(p, edge), Vector2Add(boss.destination, edge), 4, fire);
        }
        DrawRing(boss.destination,danger-2,danger+2,angle-90,angle+90,32,fire);
        DrawRing(p,danger-2,danger+2,angle+90,angle+270,32,fire);
        for (float d = 70; d < Vector2Distance(p,boss.destination); d += 80) {
            Vector2 tip = Vector2Add(p,Vector2Scale(boss.aim,d));
            Vector2 base = Vector2Subtract(tip,Vector2Scale(boss.aim,16));
            for (float sign : {-1.f,1.f})
                DrawLineEx(tip,Vector2Add(base,Vector2Scale(side,sign*0.23f)),4,ember);
        }
    } else if (boss.state == State::WarnBurst) {
        for (int i = 0; i < burstCount; ++i) {
            Vector2 dir = Boss::burstDirection(i);
            DrawLineEx(p,Vector2Add(p,Vector2Scale(dir,190)),3,ember);
            for (float d : {84.f, 152.f}) {
                Vector2 mark = Vector2Add(p,Vector2Scale(dir,d));
                DrawCircleV(mark,shotRadius+3,ink);
                DrawRing(mark,shotRadius-1,shotRadius+2,0,360,16,fire);
            }
        }
    }
    Watcher::draw(boss);
}

void drawWarning(const Enemy& enemy) {
    auto border=[](Vector2 a,Vector2 b,float thickness,Color color) {
        DrawLineEx(a,b,thickness+4,ink);
        DrawLineEx(a,b,thickness,color);
    };
    Vector2 p = enemy.center;
    bool strike = !enemy.ranged && enemy.phase == Phase::Recover && enemy.timer > meleeRecovery - 0.10f;
    if (enemy.phase == Phase::Windup || strike) {
        float angle = std::atan2(enemy.aim.y,enemy.aim.x)*RAD2DEG;
        float start = angle-meleeAngle/2, end = angle+meleeAngle/2;
        if (strike) DrawCircleSector(p,meleeRange,start,end,32,Fade(fire,0.82f));
        DrawRing(p,meleeRange-6,meleeRange+2,start,end,32,ink);
        DrawRing(p,meleeRange-4,meleeRange,start,end,32,fire);
        for (float a : {start,end})
            border(p,Vector2Add(p,Vector2Rotate({meleeRange,0},a*DEG2RAD)),3,ember);
    }
    if (enemy.phase == Phase::Track || enemy.phase == Phase::Locked) {
        bool locked = enemy.phase == Phase::Locked;
        Vector2 offset{-enemy.aim.y*shotRadius,enemy.aim.x*shotRadius};
        for (float sign : {-1.f,1.f}) {
            Vector2 edge = Vector2Add(p,Vector2Scale(offset,sign));
            if (locked) border(edge,Vector2Add(edge,Vector2Scale(enemy.aim,width+height)),3,fire);
            else for (int d=24;d<width+height;d+=30)
                border(Vector2Add(edge,Vector2Scale(enemy.aim,float(d))),
                           Vector2Add(edge,Vector2Scale(enemy.aim,float(d+15))),2,ember);
        }
    }
}

void drawTrail() {
    for (int i=0;i<3;++i) {
        const auto& f=visuals.trail[i];
        if (f.life<=0) continue;
        int x=int(f.pos.x), y=int(f.pos.y)+12;
        Color dust=Fade(Color{128,165,196,255},f.life*5);
        DrawRectangle(x-4,y,9,3,dust);
        DrawRectangle(x+3,y-4-i,4,4,dust);
        DrawRectangle(x-7,y+3,3,2,dust);
        DrawRectangle(x-3+i*3,y-8,2,2,dust);
    }
}

void drawSlash(const Combat& combat) {
    if (combat.slashLeft<=0) return;
    float life=combat.slashLeft/slashDuration;
    const Vector2 origin=combat.slashOrigin;
    const float reach=combat.slashRadius;
    const float start=combat.slashAngle-swordAngle/2, end=start+swordAngle;
    const float sweep=bladeAngle(combat);
    const float opacity=std::min(1.f,life*2.5f);
    auto point=[&](float degrees,float length) {
        return Vector2Add(origin,Vector2Rotate({length,0},degrees*DEG2RAD));
    };
    // Show both limits and the whole effective area even before the blade crosses it.
    DrawCircleSector(origin,reach,start,end,48,Fade(mint,0.24f*opacity));
    for (float angle : {start,end})
        DrawLineEx(origin,point(angle,reach),2,Fade(mint,0.84f*opacity));

    // Graduated wake, clipped to the original sector on both sides.
    float side=std::cos(combat.slashAngle*DEG2RAD)<0 ? -1.f : 1.f;
    for (int i=0;i<12;++i) {
        float a=std::clamp(sweep-side*i*4,start,end);
        float b=std::clamp(sweep-side*(i+1)*4,start,end);
        if (a==b) continue;
        float strength=opacity*(1-i/12.f);
        DrawCircleSector(origin,reach,std::min(a,b),std::max(a,b),3,Fade(mint,0.48f*strength));
        DrawRing(origin,reach*0.68f,reach,std::min(a,b),std::max(a,b),3,Fade(WHITE,0.29f*strength));
    }
    DrawLineEx(origin,point(sweep,reach),6,Fade(mint,0.55f*opacity));
    DrawLineEx(origin,point(sweep,reach),3,Fade(WHITE,opacity));

    // Keep the tapered edge at the exact hit radius.
    auto crescent=[&](float thickness,Color color) {
        Vector2 outer{},inner{};
        constexpr int segments=48;
        for (int i=0;i<=segments;++i) {
            float t=float(i)/segments;
            float angle=(combat.slashAngle+(t-0.5f)*swordAngle)*DEG2RAD;
            Vector2 dir{std::cos(angle),std::sin(angle)};
            float width=thickness*std::sqrt(life)*4*t*(1-t);
            Vector2 a=Vector2Add(combat.slashOrigin,Vector2Scale(dir,combat.slashRadius));
            Vector2 b=Vector2Subtract(a,Vector2Scale(dir,width));
            if (i>0) {
                DrawTriangle(outer,inner,a,color);
                DrawTriangle(a,inner,b,color);
            }
            outer=a;
            inner=b;
        }
    };
    crescent(10,Fade(mint,0.23f*life));
    crescent(6,Fade(mint,life));
    crescent(3,Fade(Color{220,255,250,255},std::sqrt(life)));
    float spark=std::max(0.f,(life-0.25f)/0.75f);
    if (spark<=0) return;
    for (Vector2 p : combat.slashContacts) {
        // Offset the flare along the contact tangent so it clears the held blade.
        Vector2 n=Vector2Normalize(Vector2Subtract(p,combat.slashOrigin));
        Vector2 tangent{-n.y,n.x};
        p=Vector2Add(p,Vector2Scale(tangent,n.x<0 ? 7.f : -7.f));
        p=Vector2Subtract(p,Vector2Scale(n,4));
        int x=int(p.x), y=int(p.y), r=3+int(spark*9);
        Color rim=Fade(Color{255,120,38,255},spark);
        Color hot=Fade(Color{255,235,173,255},std::sqrt(spark));
        DrawPoly(p,4,3+5*spark,0,rim);
        DrawRectangle(x-r,y-1,2*r+1,2,hot);
        DrawRectangle(x-1,y-r,2,2*r+1,hot);
        DrawPoly(p,4,2+4*spark,0,Fade(WHITE,spark));
    }
}

void drawCombat(const Combat& combat) {
    for (const auto& e : combat.enemies) {
        if (dynamic_cast<const Boss*>(e.get())) continue;
        DrawEllipse(int(e->center.x),int(e->center.y)+(e->ranged?24:12),
                    e->ranged?13.f:19.f,4,Fade(ink,0.8f));
    }
    drawTrail();
    drawSlash(combat);
    for (const Arrow& arrow : combat.arrows) {
        Vector2 tail = Vector2Subtract(arrow.tip,Vector2Scale(arrow.direction,30));
        DrawLineEx(tail,Vector2Subtract(tail,Vector2Scale(arrow.direction,15)),2,Fade(mint,0.38f));
        Vector2 base = Vector2Subtract(arrow.tip,Vector2Scale(arrow.direction,12));
        Vector2 side{-arrow.direction.y*6,arrow.direction.x*6};
        DrawLineEx(tail,base,4,mint);
        DrawTriangle(arrow.tip,Vector2Subtract(base,side),Vector2Add(base,side),mint);
    }
    for (const auto& enemy : combat.enemies) drawWarning(*enemy);
    for (const auto& enemy : combat.enemies) {
        if (const auto* boss = dynamic_cast<const Boss*>(enemy.get())) {
            drawBoss(*boss);
            continue;
        }
        Vector2 p = enemy->center;
        Color color = enemy->ranged ? Color{207,153,255,255} : Color{250,114,88,255};
        drawCreature(*enemy);
        int x = std::clamp(int(p.x),int(room.x)+36,int(room.x+room.width)-36);
        int y = int(p.y)-33;
        if (y < room.y+22) y = int(p.y)+47;
        DrawRectangle(x-35,y-2,70,9,ink);
        DrawRectangle(x-33,y,66*enemy->hp/enemyHealth,5,color);
        const char* hp = TextFormat("%d",enemy->hp);
        int half = MeasureText(hp,16)/2;
        DrawRectangle(x-half-4,y-20,half*2+8,18,ink);
        DrawText(hp,x-half,y-18,16,bone);
    }
    for (const Shot& shot : combat.shots) {
        DrawPoly(shot.center,8,shotRadius+4,0,ink);
        DrawPoly(shot.center,8,shotRadius+1,0,fire);
        DrawRectangle(int(shot.center.x)-4,int(shot.center.y)-4,8,8,ember);
        DrawRectangle(int(shot.center.x)-2,int(shot.center.y)-2,4,4,bone);
    }
}

void drawRoom(const Room& game) {
    const Player& player = game.player;
    bricks(game.floorNumber);
    BeginScissorMode(int(room.x), int(room.y), int(room.width), int(room.height));
    Vector2 p = player.position();
    DrawEllipse(int(p.x), int(p.y)+16, 17, 4, Fade(ink,0.72f));
    drawCombat(game.combat);
    drawPlayer(player,game.combat);
    EndScissorMode();
    frame(game.floorNumber, visuals.open, visuals.look(), visuals.time);

    const RunStats& stats = player.attributes();
    DrawText(TextFormat("HP  %d / %d", player.health(), stats.maxHp), 60, 24, 24, pearl);
    DrawRectangle(60, 58, 200 * player.health() / stats.maxHp, 6, teal);
    DrawText(TextFormat("FLOOR  %d / %d",game.floorNumber,Room::floorCount),396,33,24,bone);
    DrawText(player.weaponName(),740,33,26,mint);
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
    DrawRectangleRec(room, Fade(background, 0.97f));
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
        gate(game.floorNumber, visuals.open, visuals.look());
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
    Shrine::load();
    Room game;
    while (!WindowShouldClose()) {
        int oldHp = game.player.health();
        Vector2 previous = game.player.position();
        handleInput(game);
        visuals.update(game,oldHp,previous,std::min(GetFrameTime(),maxFrameTime));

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
    Shrine::unload();
    CloseWindow();
    return 0;
}
