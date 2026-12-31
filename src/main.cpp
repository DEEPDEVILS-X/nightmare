#include "Room.h"
#include "Visuals.h"
#include "Menu.h"
#include "Language.h"
#include "Viewport.h"
#include "WindowFit.h"
#include "Interface.h"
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
constexpr Color background{16,11,19,255};

Visuals visuals;

// 1 means fully open, 0 means closed.
float eyeOpenness(double seconds) {
    const double phase = std::fmod(seconds, blinkPeriod);
    if (phase >= blinkDuration) return 1.0f;
    return static_cast<float>(std::abs(2.0 * phase / blinkDuration - 1.0));
}



// The cut travels from high to low on either side. Damage is already resolved.
float bladeAngle(const Combat& combat) {
    float progress=std::min(1.f,(1-combat.slashLeft/slashDuration)/0.82f);
    float side=std::cos(combat.slashAngle*DEG2RAD)<0 ? -1.f : 1.f;
    if (combat.slashWeapon==WeaponId::BellHammer)
        return combat.slashAngle+side*18.f*std::sin(progress*PI);
    if (combat.reverseSlash) side=-side;
    return combat.slashAngle+side*(progress-0.5f)*combat.slashArc;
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
           player.activeId(), visuals.hurt > 0, visuals.time, visuals.stride);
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
        for (const auto& shot : boss.warningShots()) {
            Vector2 dir = shot.direction;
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

// A faint boundary marks the instantaneous hit. The luminous front catches up
// to that boundary and fades without changing the damage timing.
void lightWave(Vector2 center,float radius,float start,float end,float progress,Color color) {
    float t=std::clamp(progress,0.f,1.f);
    float fade=std::min(1.f,(1-t)*3.f);
    float u=std::min(1.f,t*1.25f);
    float front=radius*(1-.95f*(1-u)*(1-u));
    int segments=end-start>=359 ? 72 : 36;
    auto band=[&](float r,float thickness,Color tint,float alpha) {
        DrawRing(center,std::max(.1f,r-thickness),r,start,end,segments,Fade(tint,alpha*fade));
    };
    band(radius,2,color,.35f);
    band(front,24,color,.11f);
    band(front,13,color,.23f);
    band(front,7,color,.64f);
    band(front,2.5f,WHITE,.88f);
    band(front*(.55f+.38f*t),3,color,.46f*(1-t));
    if (end-start<359) return;
    DrawCircleV(center,18*(1-t),Fade(color,.75f*(1-t)));
    for (int i=0;i<16;++i) {
        float angle=i*22.5f*DEG2RAD;
        Vector2 dir{std::cos(angle),std::sin(angle)};
        float r=front*(.96f-.06f*(i%4));
        Vector2 point=Vector2Add(center,Vector2Scale(dir,r));
        DrawLineEx(point,Vector2Subtract(point,Vector2Scale(dir,std::min(r,14.f*(1-t)))),2,Fade(color,fade));
    }
}

void drawWarning(const Enemy& enemy) {
    auto border=[](Vector2 a,Vector2 b,float thickness,Color color) {
        DrawLineEx(a,b,thickness+4,ink);
        DrawLineEx(a,b,thickness,color);
    };
    Vector2 p = enemy.center;
    auto sweep=[&](Vector2 direction,bool strike) {
        float angle=std::atan2(direction.y,direction.x)*RAD2DEG;
        float start = angle-meleeAngle/2, end = angle+meleeAngle/2;
        if (strike) {
            DrawCircleSector(p,meleeRange,start,end,32,Fade(fire,.46f));
            lightWave(p,meleeRange,start,end,1-enemy.strikeLeft/.10f,fire);
        }
        DrawRing(p,meleeRange-6,meleeRange+2,start,end,32,ink);
        DrawRing(p,meleeRange-4,meleeRange,start,end,32,fire);
        for (float a : {start,end})
            border(p,Vector2Add(p,Vector2Rotate({meleeRange,0},a*DEG2RAD)),3,ember);
    };
    if (enemy.strikeLeft>0) sweep(enemy.strikeAim,true);
    if (enemy.phase==Phase::Windup) sweep(enemy.aim,false);
    if (enemy.phase!=Phase::Track && enemy.phase!=Phase::Locked) return;
    bool locked=enemy.phase==Phase::Locked;
    if (const auto* elite=dynamic_cast<const Elite*>(&enemy)) {
        for (const auto& shot:elite->warningShots()) {
            Vector2 direction=shot.direction;
            Vector2 end=Vector2Add(shot.center,Vector2Scale(direction,room.width+room.height));
            if (locked) {
                DrawLineEx(shot.center,end,shotRadius*2,Fade(fire,.32f));
                border(shot.center,end,3,fire);
            } else {
                for (int d=24;d<room.width+room.height;d+=30)
                    border(Vector2Add(shot.center,Vector2Scale(direction,float(d))),
                           Vector2Add(shot.center,Vector2Scale(direction,float(d+15))),2,ember);
            }
        }
        return;
    }
    Vector2 direction=enemy.aim;
    Vector2 offset{-direction.y*shotRadius,direction.x*shotRadius};
    for (float sign : {-1.f,1.f}) {
        Vector2 edge=Vector2Add(p,Vector2Scale(offset,sign));
        if (locked) border(edge,Vector2Add(edge,Vector2Scale(direction,room.width+room.height)),3,fire);
        else for (int d=24;d<room.width+room.height;d+=30)
            border(Vector2Add(edge,Vector2Scale(direction,float(d))),
                   Vector2Add(edge,Vector2Scale(direction,float(d+15))),2,ember);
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

void drawSlashArc(const Combat& combat) {
    if (combat.slashLeft<=0) return;
    float life=combat.slashLeft/slashDuration;
    const Vector2 origin=combat.slashOrigin;
    const float reach=combat.slashRadius;
    const float start=combat.slashAngle-combat.slashArc/2, end=start+combat.slashArc;
    const float sweep=bladeAngle(combat);
    const float opacity=std::min(1.f,life*2.5f);
    auto point=[&](float degrees,float length) {
        return Vector2Add(origin,Vector2Rotate({length,0},degrees*DEG2RAD));
    };
    Color tint=combat.slashWeapon==WeaponId::HolySword ? GOLD :
               combat.slashWeapon==WeaponId::TwinBlades ? VIOLET :
               mint;
    lightWave(origin,reach,start,end,1-life,tint);
    // Show both limits and the whole effective area even before the blade crosses it.
    DrawCircleSector(origin,reach,start,end,48,Fade(tint,0.24f*opacity));
    for (float angle : {start,end})
        DrawLineEx(origin,point(angle,reach),2,Fade(tint,0.84f*opacity));

    // Graduated wake, clipped to the original sector on both sides.
    float side=std::cos(combat.slashAngle*DEG2RAD)<0 ? -1.f : 1.f;
    if (combat.reverseSlash) side=-side;
    for (int i=0;i<12;++i) {
        float a=std::clamp(sweep-side*i*4,start,end);
        float b=std::clamp(sweep-side*(i+1)*4,start,end);
        if (a==b) continue;
        float strength=opacity*(1-i/12.f);
        DrawCircleSector(origin,reach,std::min(a,b),std::max(a,b),3,Fade(tint,0.48f*strength));
        DrawRing(origin,reach*0.68f,reach,std::min(a,b),std::max(a,b),3,Fade(WHITE,0.29f*strength));
    }
    DrawLineEx(origin,point(sweep,reach),6,Fade(tint,0.55f*opacity));
    DrawLineEx(origin,point(sweep,reach),3,Fade(WHITE,opacity));

    // Keep the tapered edge at the exact hit radius.
    auto crescent=[&](float thickness,Color color) {
        Vector2 outer{},inner{};
        constexpr int segments=48;
        for (int i=0;i<=segments;++i) {
            float t=float(i)/segments;
            float angle=(combat.slashAngle+(t-0.5f)*combat.slashArc)*DEG2RAD;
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
    crescent(10,Fade(tint,0.23f*life));
    crescent(6,Fade(tint,life));
    crescent(3,Fade(Color{220,255,250,255},std::sqrt(life)));
}

void drawSlash(const Combat& combat) {
    if (combat.slashLeft<=0) return;
    if (combat.slashWeapon!=WeaponId::BellHammer) drawSlashArc(combat);
    float life=combat.slashLeft/slashDuration;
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
    for (const auto& blast : combat.blasts) {
        Color color=ORANGE;
        switch (blast.source) {
        case DamageSource::Direct: color=GOLD; break;
        case DamageSource::Shock: color={255,153,62,255}; break;
        case DamageSource::BloodBurst: color={255,36,83,255}; break;
        case DamageSource::Bell: color=mint; break;
        default: break;
        }
        lightWave(blast.center,blast.radius,0,360,1-blast.left/Combat::Blast::duration,color);
    }
    for (const Arrow& arrow : combat.arrows) {
        if (arrow.target) {
            DrawLineEx(arrow.tip,Vector2Subtract(arrow.tip,Vector2Scale(arrow.direction,24)),5,VIOLET);
            DrawPoly(arrow.tip,4,7,0,WHITE);
            continue;
        }
        if (arrow.weapon==WeaponId::HolySword) {
            Vector2 side{-arrow.direction.y,arrow.direction.x};
            auto point=[&](float t,float trail) {
                return Vector2Add(arrow.tip,Vector2Subtract(Vector2Scale(side,waveHalfWidth*t),
                                                            Vector2Scale(arrow.direction,trail)));
            };
            for (int i=0;i<24;++i) {
                float a=i/12.f-1, b=(i+1)/12.f-1;
                float glow=1-.65f*std::abs((a+b)*.5f);
                for (int k=3;k>=1;--k)
                    DrawLineEx(point(a,6*k+19*a*a),point(b,6*k+19*b*b),9,Fade(GOLD,.16f*glow));
                DrawLineEx(point(a,3+16*a*a),point(b,3+16*b*b),8,Fade(GOLD,glow));
            }
            continue;
        }
        if (arrow.weapon==WeaponId::SoulWheel) {
            DrawRing(arrow.tip,8,14,0,360,24,arrow.returning ? GOLD : mint);
            DrawPoly(arrow.tip,3,8,visuals.time*540,WHITE);
            continue;
        }
        if (arrow.weapon==WeaponId::Ricochet) {
            DrawLineEx(arrow.tip,Vector2Subtract(arrow.tip,Vector2Scale(arrow.direction,18)),4,GOLD);
            DrawCircleV(arrow.tip,6,GOLD);
            continue;
        }
        Color tint=arrow.weapon==WeaponId::PoisonBow ? LIME :
                   arrow.weapon==WeaponId::BlastCrossbow ? ORANGE : mint;
        Vector2 tail = Vector2Subtract(arrow.tip,Vector2Scale(arrow.direction,30));
        DrawLineEx(tail,Vector2Subtract(tail,Vector2Scale(arrow.direction,15)),2,Fade(tint,0.38f));
        Vector2 base = Vector2Subtract(arrow.tip,Vector2Scale(arrow.direction,12));
        Vector2 side{-arrow.direction.y*6,arrow.direction.x*6};
        DrawLineEx(tail,base,4,tint);
        DrawTriangle(arrow.tip,Vector2Subtract(base,side),Vector2Add(base,side),tint);
    }
    for (const auto& enemy : combat.enemies) drawWarning(*enemy);
    for (const auto& enemy : combat.enemies) {
        if (const auto* boss = dynamic_cast<const Boss*>(enemy.get())) {
            drawBoss(*boss);
        } else {
            drawCreature(*enemy);
        }
    }
    for (const Shot& shot : combat.shots) {
        DrawPoly(shot.center,8,shotRadius+4,0,ink);
        DrawPoly(shot.center,8,shotRadius+1,0,fire);
        DrawRectangle(int(shot.center.x)-4,int(shot.center.y)-4,8,8,ember);
        DrawRectangle(int(shot.center.x)-2,int(shot.center.y)-2,4,4,bone);
    }
}

// Keep numbers and bars readable at canvas resolution.
void drawEnemyHealth(const Combat& combat) {
    for (const auto& enemy : combat.enemies) {
        if (enemy->elite || dynamic_cast<const Boss*>(enemy.get())) continue;
        Vector2 p = GetWorldToScreen2D(enemy->center, Layout::camera);
        Color color = enemy->ranged ? Color{207,153,255,255} : Color{250,114,88,255};
        int x = std::clamp(int(p.x),int(Layout::arena.x)+36,int(Layout::arena.x+Layout::arena.width)-36);
        int y = int(p.y)-27;
        if (y < Layout::arena.y+22) y = int(p.y)+39;
        y = std::clamp(y,int(Layout::arena.y)+20,int(Layout::arena.y+Layout::arena.height)-7);
        DrawRectangle(x-35,y-2,70,9,ink);
        DrawRectangle(x-33,y,66*enemy->hp/enemy->maxHp,5,color);
        const char* hp = TextFormat("%d",enemy->hp);
        int half = MeasureText(hp,16)/2;
        DrawRectangle(x-half-4,y-20,half*2+8,18,ink);
        DrawText(hp,x-half,y-18,16,bone);
    }
}

void drawRoom(const Room& game) {
    const Player& player = game.player;
    bricks(visuals.theme,visuals.hall,game.floorNumber,visuals.poolTime());
    if (game.confirming() || game.screen==Screen::Descending) {
        BeginMode2D({Layout::center,{640,462},0,.7f});
        gate(game.gateOpening());
        EndMode2D();
    }
    const auto& field = Layout::arena;
    BeginScissorMode(int(field.x), int(field.y), int(field.width), int(field.height));
    BeginMode2D(Layout::camera);
    UI::roomObject(game.hasStairs() ? Dungeon::Kind::Stairs : game.currentRoom().objectKind(),game.currentRoom().claimed);
    for (Vector2 center:game.spawnWarnings()) {
        float size=game.currentRoom().kind==Dungeon::Kind::Boss ? bossRadius : enemyRadius;
        DrawCircleV(center,size,Fade(MAROON,.48f));
        DrawRing(center,size+game.warningTime()*32,size+game.warningTime()*32+3,0,360,32,fire);
        for (int i=0;i<6;++i) {
            auto ray=Vector2Rotate({size,0},i*PI/3);
            auto bend=Vector2Add(center,Vector2Scale(Vector2Rotate(ray,.32f),.55f));
            DrawLineEx(center,bend,4,fire);
            DrawLineEx(bend,Vector2Add(center,ray),2,ember);
        }
    }
    Vector2 p = player.position();
    DrawEllipse(int(p.x), int(p.y)+16, 17, 4, Fade(ink,0.72f));
    drawCombat(game.combat);
    drawPlayer(player,game.combat);
    EndMode2D();
    drawEnemyHealth(game.combat);
    EndScissorMode();
    UI::doors(game, visuals.look(), visuals.time, visuals.tears());
    UI::hud(game);
}

void handleInput(Room& game, const Viewport& view, Menu& menu) {
    if (game.screen==Screen::Title || game.screen==Screen::Paused) {
        bool click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        auto mouse=view.toCanvas(GetMousePosition());
        if (mouse && (click || Vector2LengthSqr(GetMouseDelta())>0)) {
            for (int i=0;i<2;++i) {
                if (!CheckCollisionPointRec(*mouse,menu.button(i,game.screen))) continue;
                menu.selected=i;
                if (click) {
                    menu.act(game,MenuAction::Accept);
                    return;
                }
            }
        }
        if (IsKeyPressed(KEY_ESCAPE)) menu.act(game,MenuAction::Back);
        else if (IsKeyPressed(KEY_ENTER)) menu.act(game,MenuAction::Accept);
        else if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN)) {
            if (game.screen==Screen::Paused && !menu.confirming)
                menu.act(game,IsKeyPressed(KEY_UP) ? MenuAction::Previous : MenuAction::Next);
            else menu.act(game,MenuAction::Move);
        }
        else if (IsKeyPressed(KEY_S)) menu.act(game,MenuAction::Settings);
        else if (IsKeyPressed(KEY_T)) menu.act(game,MenuAction::Title);
        else if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT)) menu.act(game,game.screen==Screen::Paused ? MenuAction::Move : MenuAction::Language);
#ifndef NDEBUG
        else if (game.screen==Screen::Title && !menu.settings) {
            auto trial=[&](Upgrade weapon) {
                game.start();
                game.player.upgrade(weapon);
            };
            if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) {
                constexpr Upgrade gear[]{Upgrade::HolySword,Upgrade::BellHammer,Upgrade::TwinBlades,
                                         Upgrade::Spear,Upgrade::SoulWheel};
                for (int i=0;i<5;++i)
                    if (IsKeyPressed(KEY_F1+i)) { trial(gear[i]); break; }
            }
            else if (IsKeyPressed(KEY_F1)) trial(Upgrade::PoisonBow);
            else if (IsKeyPressed(KEY_F2)) trial(Upgrade::BlastCrossbow);
            else if (IsKeyPressed(KEY_F3)) trial(Upgrade::Ricochet);
            else if (IsKeyPressed(KEY_F4)) game.testElite(4);
            else if (IsKeyPressed(KEY_F6)) game.testElite(6);
            else if (IsKeyPressed(KEY_F8)) game.testElite(8);
            else if (IsKeyPressed(KEY_F5) || IsKeyPressed(KEY_F10)) {
                int build=IsKeyDown(KEY_ONE)?1:IsKeyDown(KEY_TWO)?2:IsKeyDown(KEY_THREE)?3:0;
                game.testBoss(IsKeyPressed(KEY_F5)?5:10,build);
            }
            if (game.screen!=Screen::Title) menu.selected=0;
        }
#endif
        return;
    }
    if (game.choosing()) {
        // Track E releases while play is frozen. A held key must not reopen a shrine.
        game.update(0,{},{},false,false,false,false,IsKeyDown(KEY_E));
        if (IsKeyPressed(KEY_ESCAPE)) game.pauseOrResume();
        else if (IsKeyPressed(KEY_ONE)) game.choose(0);
        else if (IsKeyPressed(KEY_TWO)) game.choose(1);
        else if (IsKeyPressed(KEY_THREE)) game.choose(2);
        return;
    }
    if (game.experience.pending && IsKeyPressed(KEY_L) &&
        (game.screen==Screen::Battle || game.screen==Screen::Victory)) {
        game.openLevelUp();
        return;
    }
    if (game.screen == Screen::Defeat || game.screen == Screen::Victory) {
        if (IsKeyPressed(KEY_ENTER)) game.start();
        else if (IsKeyPressed(KEY_T)) game.returnToTitle();
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        menu.page=0;
        menu.selected=0;
        game.pauseOrResume();
        return;
    }
    Vector2 movement{};
    if (IsKeyDown(KEY_W)) movement.y -= 1;
    if (IsKeyDown(KEY_S)) movement.y += 1;
    if (IsKeyDown(KEY_A)) movement.x -= 1;
    if (IsKeyDown(KEY_D)) movement.x += 1;
    const auto mouse = view.toWorld(GetMousePosition());
    game.update(GetFrameTime(), movement, mouse.value_or(Vector2{}), IsMouseButtonPressed(MOUSE_BUTTON_RIGHT),
                IsKeyPressed(KEY_Q), IsMouseButtonDown(MOUSE_BUTTON_LEFT), mouse.has_value(), IsKeyDown(KEY_E),
                IsKeyPressed(KEY_R), IsKeyPressed(KEY_C));
}
} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIDDEN);
    InitWindow(width / 2, height / 2, "NIGHTMARE");
    if (!IsWindowReady()) return 1;
    const int monitor = GetCurrentMonitor();
    const Vector2 origin = GetMonitorPosition(monitor);
    const WindowBounds fallback{int(origin.x), int(origin.y), GetMonitorWidth(monitor), GetMonitorHeight(monitor)};
    if (!fitToMonitor(GetWindowHandle(), fallback, double(width) / height))
        TraceLog(LOG_WARNING, "Could not fit window to monitor; keeping initial size");
    ClearWindowState(FLAG_WINDOW_HIDDEN);
#ifndef NDEBUG
    TraceLog(LOG_INFO, "VIEWPORT: client %d x %d, canvas %d x %d",
             GetScreenWidth(), GetScreenHeight(), width, height);
#endif
    SetExitKey(KEY_NULL);
    SetTargetFPS(targetFPS);
    RenderTexture2D canvas = LoadRenderTexture(width, height);
    if (!IsRenderTextureValid(canvas)) {
        TraceLog(LOG_ERROR, "Failed to create logical canvas");
        CloseWindow();
        return 1;
    }
    SetTextureFilter(canvas.texture, TEXTURE_FILTER_POINT);
    // Shrine builds its own render targets before any canvas pass.
    Shrine::load();
    Language::load();
    Menu menu;
    Room game;
    while (!WindowShouldClose()) {
        const Viewport view(GetScreenWidth(), GetScreenHeight());
        if (IsWindowMinimized() || view.scale == 0) {
            WaitTime(0.02);
            PollInputEvents();
            continue;
        }
        int oldHp = game.player.health();
        Vector2 previous = game.player.position();
        const auto previousScreen = game.screen;
        handleInput(game, view, menu);
        visuals.update(game,previousScreen,oldHp,previous,std::min(GetFrameTime(),maxFrameTime));

        BeginTextureMode(canvas);
        ClearBackground(background);
        if (game.screen == Screen::Title) {
            UI::title(eyeOpenness(GetTime()),visuals.look(),menu);
        } else {
            drawRoom(game);
            if (game.screen != Screen::Battle && game.screen != Screen::Descending)
                UI::overlay(game,visuals,menu);
        }
        EndTextureMode();

        BeginDrawing();
        ClearBackground(BLACK);
        // Framebuffer textures have their vertical axis reversed.
        DrawTexturePro(canvas.texture, {0, 0, float(width), -float(height)}, view.content,
                       {0, 0}, 0, WHITE);
        Language::drawWindowText(view);
        EndDrawing();
    }
    Language::unload();
    Shrine::unload();
    UnloadRenderTexture(canvas);
    CloseWindow();
    return 0;
}
