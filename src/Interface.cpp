#include "Interface.h"
#include "Visuals.h"
#include "Language.h"
#include "Menu.h"
#include "Minimap.h"
#include "Room.h"
#include "Layout.h"
#include "PixelArt.h"

namespace Art::UI {
using Language::tr;
namespace {
using namespace Balance;
constexpr Color night{15,10,18,255}, panel{32,19,29,255}, brass{191,139,83,255};
constexpr Color gold{241,201,137,255}, shade{97,60,49,255}, red{202,31,54,255};

void center(const char* text,int y,int size,Color color=bone) {
    Language::draw(text,(width-Language::measure(text,size))/2,y,size,color);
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

void heart(int x,int y) {
    constexpr const char* rows[]={
        "      r  r  r  ","      hrrhrrs  ","   sr rhrsss   ","   shrrrs  rr  ",
        "    srrs rhrss ","   rrssshrs  s ","  rhsrrrsrrss  "," rhrrssrrhrrrs ",
        " rhrrrsrrrsrrs "," rrrrssrrrsrss "," srrsrshrrsrss ","  srsrrhrrrss  ",
        "   ssrrhrrss   ","    ssrrrss    ","     ssrrs     ","       ss      "};
    DrawCircle(x,y,35,night);
    DrawRing({float(x),float(y)},30,33,0,360,16,brass);
    for (int i=0;i<8;++i)
        diamond(x+int(32*std::cos(i*PI/4)),y+int(32*std::sin(i*PI/4)),4,gold);
    for (int j=0;j<16;++j)
        for (int i=0;rows[j][i];++i) {
            char c=rows[j][i];
            if (c!=' ') DrawRectangle(x-24+i*3,y-24+j*3,3,3,
                c=='r' ? red : c=='s' ? Color{116,14,37,255} : Color{255,111,110,255});
        }
}

void weapon(int x,int y,WeaponId id,bool active) {
    const auto& spec=baseWeapon(id);
    plaque(x,y,50,50,active ? panel : night);
    auto point=[=](int dx,int dy){return Vector2{float(x+dx),float(y+dy)};};
    if (id==WeaponId::Scythe) {
        DrawLineEx(point(9,41),point(34,12),4,brass);
        DrawRing(point(25,28),15,20,205,353,18,mint);
    } else if (id==WeaponId::Crossbow) {
        DrawLineEx(point(10,40),point(37,13),7,brass);
        DrawLineEx(point(14,7),point(43,36),5,mint);
        DrawLineEx(point(14,7),point(12,38),2,bone);
        DrawLineEx(point(12,38),point(43,36),2,bone);
    } else if (spec.ranged()) {
        DrawRing(point(12,37),28,32,270,360,12,brass);
        DrawLineEx(point(12,7),point(42,37),2,bone);
        DrawLineEx(point(9,41),point(39,11),3,mint);
        DrawRectangle(x+34,y+10,7,6,mint);
    } else {
        DrawLineEx(point(12,38),point(39,11),6,mint);
        DrawLineEx(point(18,30),point(39,9),2,bone);
        DrawLineEx(point(10,24),point(26,40),4,brass);
        diamond(x+10,y+40,4,gold);
    }
    int size=18;
    while (size>10 && Language::measure(tr(spec.name),size)>78) --size;
    Language::draw(tr(spec.name),x+60,y+25-size/2,size,active ? mint : brass);
    if (active) diamond(x+50,y+25,5,mint);
}

void roll(int x,int y,float cooldown,float delay) {
    float ready=std::clamp(1-cooldown/delay,0.f,1.f);
    Vector2 p{float(x+25),float(y+25)};
    DrawRing(p,18,21,0,360,32,shade);
    if (ready>0) DrawRing(p,18,21,-90,-90+360*ready,32,mint);
    DrawCircle(x+31,y+17,4,bone);
    auto point=[=](int dx,int dy){return Vector2{float(x+dx),float(y+dy)};};
    DrawLineEx(point(28,21),point(19,28),5,bone);
    DrawLineEx(point(19,27),point(27,30),4,bone);
    DrawLineEx(point(27,29),point(24,37),3,bone);
    DrawLineEx(point(20,27),point(13,34),3,bone);
    DrawRectangle(x+14,y+20,9,2,bone);
    Language::draw(tr("ROLL"),x+60,y+6,14,brass);
    Language::draw(cooldown>0 ? TextFormat(tr("%.2f s"),cooldown) : tr("READY"),
             x+60,y+26,16,cooldown>0 ? bone : mint);
}
const char* upgradeLabel(Upgrade choice) {
    switch (choice) {
    case Upgrade::HeavyBlade: return tr("W05  JAWBLADE");
    case Upgrade::ThousandEyes: return tr("W06  THOUSAND EYES");
    case Upgrade::Contract: return tr("B07  BLOOD PACT");
    case Upgrade::FrozenTime: return tr("B08  FROZEN TIME");
    case Upgrade::Seal: return tr("B09  SHELL SEAL");
    case Upgrade::Sacrifice: return tr("B10  FINAL OFFERING");
    case Upgrade::Scythe: return tr("W03  SCYTHE");
    case Upgrade::Crossbow: return tr("W04  CROSSBOW");
    case Upgrade::Potion: return TextFormat(tr("POTION  +1    [R] HEAL %d"),potionHeal);
    case Upgrade::Whetstone: return TextFormat(tr("WHETSTONE  +%d DMG"),whetstoneDamage);
    case Upgrade::Frenzy: return TextFormat(tr("FRENZY  +%d DMG / %d FIGHTS"),frenzyDamage,frenzyDuration);
    case Upgrade::Heart: return TextFormat(tr("WARM HEART  +%d HP"),heartHeal);
    case Upgrade::Crystal: return TextFormat(tr("CRYSTAL  +%d HP AND MAX HP"),crystalHealth);
    case Upgrade::SwordPower: return TextFormat(tr("MELEE DAMAGE  +%d"),levelSword);
    case Upgrade::ArrowPower: return TextFormat(tr("DAMAGE PER ARROW  +%d"),levelArrow);
    case Upgrade::Vitality: return TextFormat(tr("HP AND MAX HP  +%d"),levelHealth);
    case Upgrade::Damage: return TextFormat(tr("BOTH WEAPONS  +%d DMG"), damageBonus);
    case Upgrade::Health: return TextFormat(tr("HP AND MAX HP  +%d"), healthBonus);
    case Upgrade::Speed: return TextFormat(tr("MOVE SPEED  +%.0f"), speedBonus);
    case Upgrade::Reach: return TextFormat(tr("MELEE RANGE  +%.0f"), rangeBonus);
    case Upgrade::Spread: return tr("RANGED  +1 ARROW");
    case Upgrade::Roll: return TextFormat(tr("ROLL COOLDOWN  -%.2f s"), cooldownReduction);
    }
    return "";
}

const char* resultText(Upgrade choice, const RunStats& stats) {
    switch (choice) {
    case Upgrade::Contract: return TextFormat(tr("Heal %d HP after each fight"),contractHeal);
    case Upgrade::FrozenTime: return TextFormat(tr("Roll %.2f s, same distance"),extendedRollDuration);
    case Upgrade::Seal: return tr("Block first hit each fight");
    case Upgrade::Sacrifice: return TextFormat(tr("Both +%d DMG   Max HP -%d (%d)"),sacrificeDamage,sacrificeCost,stats.maxHp);
    case Upgrade::HeavyBlade:
    case Upgrade::ThousandEyes:
    case Upgrade::Scythe:
    case Upgrade::Crossbow: return ""; // Shown in the comparison panel.
    case Upgrade::Potion: return TextFormat(tr("Potions %d / %d"),stats.potions,potionLimit);
    case Upgrade::Heart:
    case Upgrade::Crystal: return TextFormat(tr("HP %d / %d"),stats.hp,stats.maxHp);
    case Upgrade::Whetstone:
    case Upgrade::Frenzy:
    case Upgrade::SwordPower:
    case Upgrade::ArrowPower:
    case Upgrade::Damage: return TextFormat(tr("Melee %d    Arrow %d"), stats.melee().damage, stats.ranged().damage);
    case Upgrade::Vitality:
    case Upgrade::Health: return TextFormat(tr("HP %d / %d"), stats.hp, stats.maxHp);
    case Upgrade::Speed: return TextFormat(tr("%.0f px/s"), stats.speed);
    case Upgrade::Reach: return TextFormat(tr("%.0f px"), stats.melee().reach);
    case Upgrade::Spread: return TextFormat(tr("%d arrows per shot"), stats.ranged().arrows);
    case Upgrade::Roll: return TextFormat(tr("%.2f s per roll"), stats.rollDelay);
    }
    return "";
}

void stats(const RunStats& s) {
    plaque(376,552,528,72);
    auto m=s.melee(), r=s.ranged();
    center(TextFormat(tr("%s %d   RANGE %.0f   %s %d x %d"),tr(m.name),m.damage,m.reach,tr(r.name),r.damage,r.arrows),565,16);
    center(TextFormat(tr("SPEED %.0f      ROLL %.2f s"),s.speed,s.rollDelay),592,18);
}

void comparisonLine(const char* label,const WeaponStats& w,int y,Color color) {
    const char* details = w.ranged()
        ? TextFormat(tr("%d x%d   %.2fs   SPD %.0f"),w.damage,w.arrows,w.interval,w.speed)
        : TextFormat(tr("%d DMG   %.2fs   R %.0f   %.0f deg"),w.damage,w.interval,w.reach,w.angle);
    const char* line=TextFormat("%s  %s   %s",label,tr(w.name),details);
    int size=16;
    while (size>10 && Language::measure(line,size)>398) --size;
    Language::draw(line,482,y,size,color);
}

void rewards(const Room& game,const Visuals& visuals) {
    bool level=game.screen==Screen::LevelUp;
    bool shrine=game.screen==Screen::Reward;
    bool elite=!level && game.currentRoom().kind==Dungeon::Kind::Elite;
    const char* reward=game.floorNumber==4 ? tr("JAW CHEST") :
                       game.floorNumber==6 ? tr("INVERTED SHRINE") : tr("SEALED CHEST");
    center(elite ? reward : level ? TextFormat(tr("LEVEL UP    %d LEFT"),game.experience.pending) :
           shrine ? tr("SHRINE BLESSING") : tr("CHEST    PICK ONE"),135,28);
    const auto& choices=game.offers();
    if (choices.empty()) center(tr("ALL BLESSINGS AT MAX"),320,22,gold);
    for (int i=0;i<int(choices.size());++i) {
        Upgrade choice=choices[i];
        RunStats preview=game.player.attributes();
        bool active=preview.apply(choice);
        int y=196+i*112;
        plaque(376,y,528,94,panel);
        plaque(397,y+20,62,52);
        Language::draw(TextFormat("[%d]",i+1),410,y+33,24,active ? mint : shade);
        if (choice==Upgrade::Scythe || choice==Upgrade::Crossbow ||
            choice==Upgrade::HeavyBlade || choice==Upgrade::ThousandEyes) {
            const auto& current=game.player.attributes();
            bool melee=choice==Upgrade::Scythe || choice==Upgrade::HeavyBlade;
            Language::draw(active ? upgradeLabel(choice) : tr("UNAVAILABLE"),484,y+8,18,active ? mint : shade);
            comparisonLine(tr("NOW"),melee ? current.melee() : current.ranged(),y+36,bone);
            if (active) comparisonLine(tr("NEW"),melee ? preview.melee() : preview.ranged(),y+63,gold);
            continue;
        }
        Language::draw(upgradeLabel(choice),484,y+17,20,active ? bone : shade);
        const char* result=active ? resultText(choice,preview) : tr("MAX");
        int size=18;
        while (elite && size>12 && Language::measure(result,size)>398) --size;
        Language::draw(result,484,y+53,size,active ? gold : shade);
        if (shrine && !elite) {
            int k=int(choice);
            Language::draw(TextFormat("%d/%d",preview.stacks[k],shrineLimits[k]),840,y+53,16,brass);
        }
    }
    if (shrine && visuals.event==Event::Walls && visuals.eventRoom==visuals.roomId) {
        Shrine::rewardWalls(visuals.theme,visuals.eventTime,visuals.leftFirst);
    } else {
        for (int x : {152,1130}) {
            diamond(x,596,56,shade);
            diamond(x,596,53,night);
            Shrine::sigil(x,596,0,0,1);
        }
    }
    stats(game.player.attributes());
}
void prompt(const char* text,int y,int w) {
    plaque((width-w)/2,y,w,54);
    center(text,y+14,24,mint);
}
void buttons(const Menu& menu,Screen screen,const char* first,const char* second) {
    for (int i=0;i<2;++i) {
        auto box=menu.button(i,screen);
        bool active=menu.selected==i;
        plaque(int(box.x),int(box.y),int(box.width),int(box.height),active ? panel : night);
        if (active) {
            diamond(int(box.x)+22,int(box.y)+27,6,gold);
            diamond(int(box.x+box.width)-22,int(box.y)+27,6,gold);
        }
        center(i==0 ? first : second,int(box.y)+15,23,active ? mint : brass);
    }
}
} // namespace

void title(float open,int look,const Menu& menu) {
    Shrine::title(open,look);
    if (!menu.settings) {
        center("NIGHTMARE",424,80,shade);
        center("NIGHTMARE",418,80);
        rule(515,256);
    }
    if (menu.settings) {
        plaque(418,452,444,226);
        center(tr("SETTINGS"),473,32,gold);
        rule(516,155);
        buttons(menu,Screen::Title,tr("LANGUAGE   < English >"),tr("BACK   [ESC]"));
        return;
    }
    buttons(menu,Screen::Title,tr("START GAME   [ENTER]"),tr("SETTINGS   [S]"));
#ifndef NDEBUG
    center(tr("F4 / F6 / F8   ELITES       F5 / F10   BOSSES"),678,18,gold);
#endif
}

static void crown(int x,int y) {
    DrawRectangle(x-10,y,21,5,gold);
    for (int i=-1;i<=1;++i) {
        DrawRectangle(x+8*i-2,y-6,5,8,gold);
        diamond(x+9*i,y-7,3,ember);
    }
}

void doors(const Room& game,int look,float time,float eventTime) {
    const auto& current=game.currentRoom();
    for (int i=0;i<4;++i) {
        int target=current.neighbors[i];
        if (target==Dungeon::noRoom) continue;
        bool mainPath=target==current.nextOnMainPath;
        const auto& next=game.currentFloor().rooms.at(target);
        bool eliteDoor=next.kind==Dungeon::Kind::Elite && !next.cleared;
        if (i==0 && current.kind!=Dungeon::Kind::Boss) {
            Shrine::doorway(!game.locked(),look,time,eventTime);
            if (eliteDoor) crown(int(Layout::north.x),int(Layout::north.y)-26);
            if (!game.locked()) {
                for (int j=0;j<3;++j)
                    DrawRectangle(int(Layout::north.x)-28-j*5,int(Layout::north.y)-16+j*6,
                                  56+j*10,3,mainPath ? gold : mint);
            }
            continue;
        }
        auto slot=Layout::doorSlots[i];
        int x=int(slot.x+slot.width/2), y=int(slot.y+slot.height/2);
        DrawRectangleRec(slot,night);
        DrawRectangleLinesEx(slot,2,shade);
        if (eliteDoor) crown(x,y-(i==2 ? -18 : 32));
        if (game.locked()) {
            for (int j=-5;j<=5;++j)
                for (int sign : {-1,1}) {
                    int dx=i%2==0 ? j*5 : sign*j*3, dy=i%2==0 ? sign*j : j*5;
                    DrawEllipse(x+dx,y+dy,5,3,brass);
                    DrawEllipse(x+dx,y+dy,3,1,night);
                }
            DrawEllipse(x,y,15,7,panel);
            DrawRectangle(x-12,y,24,2,red);
            continue;
        }
        Color edge=mainPath ? gold : mint;
        if (i%2==0) {
            for (int j=-1;j<=1;++j) DrawRectangle(x-22-j*4,y+j*4,44+j*8,2,edge);
        } else {
            int sign=i==1 ? 1 : -1;
            for (int j=-1;j<=1;++j)
                DrawRectangle(x+sign*j*10,y-18-j*4,3,36+j*8,edge);
        }
    }
}

void roomObject(Dungeon::Kind kind,bool claimed) {
    int x=int(playerSpawn.x), y=int(playerSpawn.y);
    if (kind==Dungeon::Kind::Chest) {
        if (claimed) {
            plaque(x-28,y-32,56,12,panel);
            plaque(x-28,y-6,56,25,panel);
            DrawRectangle(x-23,y-3,46,9,night);
            DrawRectangle(x-25,y+7,50,3,shade);
            return;
        }
        plaque(x-28,y-19,56,38,panel);
        DrawRectangle(x-26,y-5,52,4,brass);
        diamond(x,y-3,7,gold);
        diamond(x,y-3,3,night);
    } else if (kind==Dungeon::Kind::Shrine) {
        DrawRectangle(x-25,y+14,50,6,brass);
        for (int i=-1;i<=1;++i) {
            int top=y-(i==0 ? 24 : 12);
            DrawRectangle(x+i*18-3,top,6,y+14-top,bone);
            if (!claimed) diamond(x+i*18,top-7,5,mint);
        }
    } else if (kind==Dungeon::Kind::Stairs) {
        plaque(x-34,y-26,68,52);
        for (int i=0;i<4;++i) DrawRectangle(x-12-i*5,y-16+i*10,24+i*10,5,gold);
    }
}

static const char* explorationHint(const Room& game) {
    if (game.locked()) return tr("DOORS LOCKED    -    DEFEAT ALL ENEMIES");
    int door=game.nearbyDoor();
    if (door!=Dungeon::noRoom) {
        const char* names[]={tr("NORTH"),tr("EAST"),tr("SOUTH"),tr("WEST")};
        int target=game.currentRoom().neighbors[door];
        const auto& next=game.currentFloor().rooms.at(target);
        if (next.kind==Dungeon::Kind::Boss && game.floorNumber==Room::floorCount)
            return tr("[E]  FINAL BATTLE    -    NO RETURN");
        if (next.kind==Dungeon::Kind::Elite && !next.cleared)
            return tr("[E]  CHALLENGE ELITE");
        return TextFormat(tr("[E]  GO %s    -    ROOM %d"),names[door],target);
    }
    if (game.hasStairs()) {
        if (!game.nearObject()) return tr("MOVE TO THE STAIRS IN THE CENTER");
        if (game.confirming()) return game.pendingElite() ?
            tr("REWARDS AND ELITE REMAIN    [E] AGAIN TO DESCEND    ESC CANCEL") :
            tr("UNCLAIMED REWARDS    [E] AGAIN TO DESCEND    ESC CANCEL");
        return TextFormat(tr("[E]  DESCEND TO FLOOR %d"),game.floorNumber+1);
    }
    if (game.nearObject()) {
        if (game.currentRoom().objectKind()==Dungeon::Kind::Shrine)
            return game.currentRoom().claimed ? tr("SHRINE EXHAUSTED") : tr("[E]  CHOOSE A BLESSING");
        return game.currentRoom().claimed ? tr("EMPTY CHEST") : tr("[E]  OPEN CHEST");
    }
    return tr("APPROACH A DOOR AND PRESS [E]    -    GOLD MARKS THE MAIN PATH");
}

void hud(const Room& game) {
    const Player& player=game.player;
    const auto& s=player.attributes();
    Minimap::draw(Minimap::build(game));
    constexpr auto map=Layout::minimap;
    constexpr int labelSize=18;
    static_assert(map.y>=labelSize+4, "Leave padding above the minimap");
    const char* floorLabel=TextFormat(tr("FLOOR  %d / %d"),game.floorNumber,Room::floorCount);
    DrawRectangleRec({map.x,0,map.width,map.y},night);
    Language::draw(floorLabel,int(map.x+(map.width-Language::measure(floorLabel,labelSize))/2),
             int(map.y-labelSize)/2,labelSize,gold);
    int x=int(Layout::hp.x), y=int(Layout::hp.y);
    plaque(x,y,int(Layout::hp.width),int(Layout::hp.height));
    heart(x+41,y+40);
    Language::draw(TextFormat(tr("HP %d / %d"),player.health(),s.maxHp),x+80,y+16,16,bone);
    health(x+80,y+44,110,player.health(),s.maxHp);
    const auto bag=Layout::inventory;
    plaque(int(bag.x),int(bag.y),int(bag.width),int(bag.height));
    Language::draw(TextFormat(tr("[R] POTIONS  %d/%d"),s.potions,potionLimit),
             int(bag.x)+12,int(bag.y)+12,17,s.potions ? gold : brass);
    if (s.frenzyRooms>0 || s.whetstones>0) {
        plaque(int(bag.x),486,int(bag.width),60);
        Language::draw(TextFormat(tr("WHETSTONE  %d/%d"),s.whetstones,whetstoneLimit),20,496,16,gold);
        Language::draw(TextFormat(tr("FRENZY  %d FIGHTS"),s.frenzyRooms),20,519,16,s.frenzyRooms ? mint : brass);
    }

    const auto& xp=game.experience;
    const auto meter=Layout::experience;
    x=int(meter.x); y=int(meter.y);
    plaque(x,y,int(meter.width),int(meter.height));
    Language::draw(TextFormat(tr("LV %d"),xp.level),x+12,y+10,17,bone);
    Language::draw(TextFormat(tr("XP %d/%d"),xp.xp,xp.required()),x+82,y+10,15,gold);
    DrawRectangle(x+12,y+33,180,7,shade);
    DrawRectangle(x+12,y+33,180*xp.xp/xp.required(),7,mint);
    Language::draw(xp.pending ? TextFormat(tr("[L]  UPGRADE x%d"),xp.pending) : tr("DEFEAT FOES FOR XP"),
             x+12,y+48,14,xp.pending ? mint : (Language::chinese() ? gold : brass));

    const auto status=Layout::status;
    x=int(status.x); y=int(status.y);
    plaque(x,y,int(status.width),int(status.height));
    Language::draw(TextFormat(tr("ROOM %d"),game.currentRoom().id),x+12,y+14,18,bone);
    Language::draw(TextFormat(tr("VISITED %d/%d"),game.visitedCount(),game.roomCount()),x+12,y+40,16,gold);
    Language::draw(TextFormat(tr("KILLS %d"),game.kills),x+12,y+61,16,gold);
    DrawRectangle(x+10,y+86,136,2,shade);
    weapon(x+12,y+100,s.meleeId,!player.usingBow());
    weapon(x+12,y+162,s.rangedId,player.usingBow());
    roll(x+12,y+222,player.cooldown(),s.rollDelay);
    DrawRectangle(x+10,y+278,136,2,shade);
    Language::draw(tr("OBJECTIVE"),x+12,y+289,14,gold);
    const Boss* boss=game.liveBoss();
    const char* goal=game.hasStairs() ? tr("DESCEND") : tr("EXPLORE");
    if (game.locked()) goal=boss ? tr("SLAY THE WATCHER") : tr("CLEAR THE ROOM");
    if (game.choosing()) goal=tr("PICK AN UPGRADE");
    if (game.screen==Screen::Victory) goal=tr("VICTORY");
    if (game.screen==Screen::Defeat) goal=tr("DEFEAT");
    int size=16;
    while (size>10 && Language::measure(goal,size)>int(status.width)-20) --size;
    Language::draw(goal,x+12,y+312,size,bone);

    if (player.shieldReady()) center(tr("SHIELD READY"),32,18,mint);
    if (game.screen==Screen::Battle && game.locked() && game.currentRoom().kind==Dungeon::Kind::Elite) {
        const auto& enemy=*game.combat.enemies.front();
        const char* name=game.floorNumber==4 ? tr("JAW HOUND") :
                         game.floorNumber==6 ? tr("INVERTED EYE") : tr("STITCHED EXECUTIONER");
        const auto bar=Layout::bossBar;
        plaque(int(bar.x),int(bar.y),int(bar.width),int(bar.height),panel);
        health(int(bar.x)+6,int(bar.y)+3,int(bar.width)-12,enemy.hp,enemy.maxHp);
        crown(374,706);
        Language::draw(name,110,694,18,gold);
        Language::draw(TextFormat("%d / %d",enemy.hp,enemy.maxHp),914,694,18,bone);
    } else if (game.screen==Screen::Battle && boss) {
        const auto bar=Layout::bossBar;
        plaque(int(bar.x),int(bar.y),int(bar.width),int(bar.height));
        health(int(bar.x)+6,int(bar.y)+3,int(bar.width)-12,boss->hp,boss->maxHp);
        Language::draw(TextFormat(tr("WATCHER  %d/%d"),boss->hp,boss->maxHp),142,696,18,bone);
        Language::draw(tr("RMB  ROLL   ESC  PAUSE"),938,696,16,mint);
    } else if (game.screen==Screen::Battle) {
        center(explorationHint(game),694,18,mint);
    } else if (game.choosing()) {
        constexpr const char* keys[]={"","[1]","[1]  [2]","[1]  [2]  [3]"};
        center(TextFormat(tr("%s    ESC  CLOSE"),keys[game.offers().size()]),694,18,mint);
    }
}

void overlay(const Room& game,const Visuals& visuals,const Menu& menu) {
    const float open=visuals.open;
    const int look=visuals.look();
    const auto bounds=Layout::overlay;
    plaque(int(bounds.x),int(bounds.y),int(bounds.width),int(bounds.height));
    if (game.screen==Screen::Paused) {
        Shrine::sigil(640,226,open,look,2);
        if (menu.confirming) {
            center(tr("Quit without saving progress?"),314,28,gold);
            buttons(menu,game.screen,tr("YES"),tr("NO"));
        } else {
            center(tr("PAUSED"),299,46);
            buttons(menu,game.screen,tr("RESUME   [ESC]"),tr("MAIN MENU   [T]"));
        }
        rule(362,216);
        center(tr("UP / DOWN    ENTER TO SELECT"),532,16,brass);
        stats(game.player.attributes());
    } else if (game.choosing()) {
        rewards(game,visuals);
    } else {
        bool lost=game.screen==Screen::Defeat;
        if (!lost && visuals.event==Event::Reflection) Shrine::reflection(1126,612,visuals.eventTime);
        Shrine::sigil(640,216,open,look,2);
        center(lost ? tr("DEFEAT") : tr("VICTORY"),289,58,lost ? Color{255,99,95,255} : gold);
        rule(378,246);
        center(TextFormat(tr("FLOOR  %d / %d      KILLS  %d"),game.floorNumber,Room::floorCount,game.kills),410,26);
        prompt(tr("ENTER  RESTART      T  TITLE"),496,540);
    }
}
}
