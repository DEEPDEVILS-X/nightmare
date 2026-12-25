#include "Interface.h"
#include "Room.h"
#include "PixelArt.h"

namespace Art::UI {
namespace {
using namespace Balance;
constexpr Color night{15,10,18,255}, panel{32,19,29,255}, brass{191,139,83,255};
constexpr Color gold{241,201,137,255}, shade{97,60,49,255}, red{202,31,54,255};

void center(const char* text,int y,int size,Color color=bone) {
    DrawText(text,(width-MeasureText(text,size))/2,y,size,color);
}

void diamond(int x,int y,int r,Color c) {
    DrawPoly({float(x),float(y)},4,float(r),0,c);
}

void plaque(int x,int y,int w,int h,Color fill=night) {
    DrawRectangle(x-3,y-3,w+6,h+6,night);
    DrawRectangle(x,y,w,h,shade);
    DrawRectangle(x+2,y+2,w-4,h-4,fill);
    DrawRectangle(x+6,y,w-12,2,brass);
    for (int a : {x+2,x+w-3}) for (int b : {y+2,y+h-3}) {
        diamond(a,b,5,shade);
        diamond(a,b,3,gold);
    }
}

void rule(int y,int spread) {
    DrawRectangle(width/2-spread,y,spread*2,2,shade);
    for (int s : {-1,1}) {
        diamond(width/2+s*spread,y,4,brass);
        diamond(width/2+s*17,y,4,brass);
    }
    diamond(width/2,y,9,brass);
    diamond(width/2,y,5,panel);
}

void health(int x,int y,int w,int hp,int maxHp) {
    int fill=w*hp/maxHp;
    DrawRectangle(x,y,w,14,Color{56,25,36,255});
    DrawRectangle(x,y,fill,14,Color{127,10,38,255});
    DrawRectangle(x,y+1,fill,9,red);
    DrawRectangle(x,y+2,fill,2,Color{255,116,111,255});
    for (int i=1;i<10;++i) DrawRectangle(x+w*i/10,y,2,14,Fade(night,0.72f));
}

void heart() {
    constexpr const char* rows[]={
        "      r  r  r  ","      hrrhrrs  ","   sr rhrsss   ","   shrrrs  rr  ",
        "    srrs rhrss ","   rrssshrs  s ","  rhsrrrsrrss  "," rhrrssrrhrrrs ",
        " rhrrrsrrrsrrs "," rrrrssrrrsrss "," srrsrshrrsrss ","  srsrrhrrrss  ",
        "   ssrrhrrss   ","    ssrrrss    ","     ssrrs     ","       ss      "};
    DrawCircle(61,43,35,night);
    DrawRing({61,43},30,33,0,360,16,brass);
    for (int i=0;i<8;++i)
        diamond(61+int(32*std::cos(i*PI/4)),43+int(32*std::sin(i*PI/4)),4,gold);
    for (int j=0;j<16;++j)
        for (int i=0;rows[j][i];++i) {
            char c=rows[j][i];
            if (c!=' ') DrawRectangle(37+i*3,19+j*3,3,3,
                c=='r' ? red : c=='s' ? Color{116,14,37,255} : Color{255,111,110,255});
        }
}

void weapon(bool bow) {
    plaque(742,18,50,50);
    if (bow) {
        DrawRing({754,55},28,32,270,360,12,brass);
        DrawLineEx({754,25},{784,55},2,bone);
        DrawLineEx({751,59},{781,29},3,mint);
        DrawRectangle(776,28,7,6,mint);
    } else {
        DrawLineEx({754,56},{781,29},6,mint);
        DrawLineEx({760,48},{781,27},2,bone);
        DrawLineEx({752,42},{768,58},4,brass);
        diamond(752,58,4,gold);
    }
}

void roll(float cooldown,float delay) {
    float ready=std::clamp(1-cooldown/delay,0.f,1.f);
    plaque(956,18,50,50);
    DrawRing({981,43},18,21,0,360,32,shade);
    if (ready>0) DrawRing({981,43},18,21,-90,-90+360*ready,32,mint);
    DrawCircle(987,35,4,bone);
    DrawLineEx({984,39},{975,46},5,bone);
    DrawLineEx({975,45},{983,48},4,bone);
    DrawLineEx({983,47},{980,55},3,bone);
    DrawLineEx({976,45},{969,52},3,bone);
    DrawRectangle(970,38,9,2,bone);
    plaque(1016,22,226,42);
    DrawText(cooldown>0 ? TextFormat("ROLL  %.2f s",cooldown) : "ROLL  READY",
             1030,32,22,cooldown>0 ? bone : mint);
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

void stats(const RunStats& s) {
    plaque(200,556,880,58);
    center(TextFormat("SWORD %d   RANGE %.0f      BOW %d x %d      SPEED %.0f      ROLL %.2f s",
                      s.sword,s.reach,s.arrow,s.arrows,s.speed,s.rollDelay),575,20);
}

void rewards(const Room& game,float eventTime) {
    center("CHOOSE ONE UPGRADE",135,34);
    DrawText("KEY",248,192,16,gold);
    DrawText("UPGRADE",340,192,16,gold);
    DrawText("AFTER UPGRADE",752,192,16,gold);
    for (int i=0;i<3;++i) {
        Upgrade choice=game.offers[i];
        RunStats preview=game.player.attributes();
        preview.apply(choice);
        int y=219+i*104;
        plaque(208,y,864,82,panel);
        plaque(235,y+15,62,52);
        DrawText(TextFormat("[%d]",i+1),248,y+28,24,mint);
        DrawText(upgradeLabel(choice),340,y+29,22,bone);
        DrawRectangle(728,y+14,2,54,shade);
        DrawText(resultText(choice,preview),752,y+29,22,gold);
    }
    if (game.floorNumber==3 || game.floorNumber==4) {
        Shrine::rewardWalls(game.floorNumber,eventTime,game.player.position().x>=playerSpawn.x);
    } else for (int x : {137,1143}) {
        diamond(x,364,56,shade);
        diamond(x,364,53,night);
        Shrine::sigil(x,364,0,0,1);
    }
    stats(game.player.attributes());
}

void prompt(const char* text,int y,int w) {
    plaque((width-w)/2,y,w,54);
    center(text,y+14,24,mint);
}
} // namespace

void title(float open,int look) {
    Shrine::title(open,look);
    center("NIGHTMARE",424,80,shade);
    center("NIGHTMARE",418,80);
    rule(515,256);
    prompt("PRESS ENTER",550,284);
#ifndef NDEBUG
    center("F5   BOSS TEST",632,18,gold);
#endif
}

void hud(const Room& game) {
    const Player& player=game.player;
    const RunStats& s=player.attributes();
    plaque(69,15,230,56);
    DrawText(TextFormat("HP  %d / %d",player.health(),s.maxHp),104,21,22,bone);
    health(101,48,186,player.health(),s.maxHp);
    heart();
    plaque(378,22,176,42);
    DrawText(TextFormat("FLOOR  %d / %d",game.floorNumber,Room::floorCount),390,33,22,bone);
    weapon(player.usingBow());
    DrawText(player.weaponName(),808,31,24,bone);
    roll(player.cooldown(),s.rollDelay);
    if (game.screen!=Screen::Battle) return;
    if (floors[game.floorNumber-1].boss) {
        const Enemy& boss=*game.combat.enemies.front();
        center(TextFormat("THE WATCHER    %d / %d",boss.hp,bossHealth),664,20);
        plaque(256,690,768,22);
        health(260,694,760,boss.hp,bossHealth);
    } else {
        plaque(100,670,1080,40);
        center("WASD  MOVE      MOUSE  AIM      LMB  ATTACK      Q  SWITCH      RMB  ROLL      ESC  PAUSE",681,18);
    }
}

void overlay(const Room& game,float time,float open,int look) {
    DrawRectangleRec(room,Fade(night,0.94f));
    DrawRectangleLinesEx({room.x+12,room.y+12,room.width-24,room.height-24},2,shade);
    for (int x : {74,1206}) for (int y : {106,646}) {
        diamond(x,y,12,brass);
        diamond(x,y,8,night);
        diamond(x,y,4,gold);
    }
    if (game.screen==Screen::Paused) {
        Shrine::sigil(640,226,open,look,2);
        center("PAUSED",307,48);
        rule(380,216);
        prompt("ESC  TO RESUME",412,320);
        stats(game.player.attributes());
    } else if (game.screen==Screen::Reward) {
        rewards(game,time);
    } else if (game.screen==Screen::Cleared) {
        Upgrade chosen=game.offers[game.selected];
        center(upgradeLabel(chosen),138,30,gold);
        center(resultText(chosen,game.player.attributes()),185,24);
        gate();
        prompt(TextFormat("[ E ]   ENTER FLOOR %d",game.floorNumber+1),489,392);
        stats(game.player.attributes());
    } else {
        bool lost=game.screen==Screen::Defeat;
        if (!lost) Shrine::reflection(1072,375,time);
        Shrine::sigil(640,216,open,look,2);
        center(lost ? "DEFEAT" : "VICTORY",289,58,lost ? Color{255,99,95,255} : gold);
        rule(378,246);
        center(TextFormat("FLOOR  %d / %d      KILLS  %d",game.floorNumber,Room::floorCount,game.kills),410,26);
        prompt("ENTER  RESTART      T  TITLE",496,540);
    }
}
}
