#include "Room.h"
#include "raymath.h"
#include <cmath>
#include <set>
#include <iostream>
#include <stdexcept>

namespace {
using W = WeaponId;
using U = Upgrade;
// Fixed training target keeps damage and kill thresholds independent of campaign tuning.
constexpr auto trainingTarget=[] {
    auto stats=Balance::ordinary;
    stats.hp=90;
    return stats;
}();
int checks=0;
void check(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
    assert(ok);
    ++checks;
}
bool near(float a,float b) { return std::abs(a-b)<.001f; }

void gear() {
    RunStats s;
    s.apply(U::Whetstone);
    s.apply(U::Damage);
    check(s.melee().damage==38,"W01 with I02 and B01");
    s.apply(U::Scythe);
    check(s.melee().damage==52 && s.ranged().damage==26,"W03 with same bonuses");
    s.apply(U::Frenzy);
    s.apply(U::Damage);

    s.apply(U::Reach);
    s.apply(U::Spread);
    s.apply(U::Crossbow);
    auto m=s.melee(), r=s.ranged();
    check(m.damage==66 && m.reach==169 && m.angle==160 && near(m.interval,.68f),"W03 effective");
    check(r.damage==36 && r.arrows==2 && r.speed==740 && near(r.interval,.23f),"W04 effective");
    s.onClear();
    check(s.melee().damage==66 && s.ranged().damage==36,"first fight");
    s.onClear();
    check(s.melee().damage==56 && s.ranged().damage==26,"expire temporary damage");
    check(s.apply(U::Scythe) && s.apply(U::Crossbow),"duplicates allowed");
    s.equip(W::HeavyBlade);
    s.equip(W::ThousandEyes);
    auto preview=s;
    check(preview.apply(U::Scythe) && preview.apply(U::Crossbow),"ordinary gear after elite");
    m=s.melee();
    check(m.damage==70 && m.reach==179 && m.angle==150 && near(m.interval,.55f),"W05 effective");
    check(s.ranged().damage==35 && s.ranged().arrows==4,"W06 permanent bonuses");
}

void fight() {
    Player p;
    Combat c;
    auto tick=[&](int n){while (n--) p.update(.05f,{}, {900,420},false);};
    p.attack(c);
    p.upgrade(U::Scythe);
    p.switchWeapon();
    tick(8);
    p.attack(c);
    check(c.arrows.empty() && near(p.collection(false)[0].weapon->remaining(),.05f),
          "shared interval and inactive weapon tick");
    tick(1);
    p.attack(c);
    p.upgrade(U::Crossbow);
    p.upgrade(U::Frenzy);
    p.attack(c);
    p.switchWeapon();
    p.attack(c);
    check(c.slashArc==120 && c.slashRadius==125 && c.arrows.size()==1,"pickup and Q do not bypass cooldown");
    c.update(.05f,p);
    const auto& old=c.arrows.front();
    check(old.damage==18 && old.speed==600 && old.direction.x==1 &&
          near(old.tip.x,Balance::playerSpawn.x+30),"old arrow snapshot");
    tick(6);
    p.switchWeapon();
    p.attack(c);
    check(c.arrows.size()==1,"bow still cooling");
    tick(1);
    p.attack(c);
    check(c.arrows.size()==2 && c.arrows.back().speed==740 && c.arrows.back().damage==24,"crossbow ready");
    p.switchWeapon();
    tick(4);
    p.attack(c);
    check(c.slashArc==120,"crossbow interval blocks melee");
    tick(1);
    auto target=[&](float distance,float degrees) {
        auto point=Vector2Add(p.position(),Vector2Rotate({distance,0},degrees*DEG2RAD));
        c.enemies.push_back(std::make_unique<Chaser>(point,trainingTarget));
    };
    target(154,79);
    target(80,-81);
    target(156,0);
    p.attack(c);
    check(c.slashArc==160 && c.slashRadius==155 && c.enemies[0]->hp==36 &&
          c.enemies[1]->hp==90 && c.enemies[2]->hp==90,"scythe arc, radius and damage");
    tick(13);
    p.attack(c);
    check(c.enemies[0]->hp==36,"scythe cooldown");
    tick(1);
    p.attack(c);
    check(c.enemies[0]->hp==0,"next scythe attack");
}

void elite() {
    RunStats s;
    s.equip(W::HeavyBlade);
    s.equip(W::ThousandEyes);
    s.apply(U::Spread);
    s.apply(U::Spread);
    Combat c;
    Player player;
    auto p=player.position();
    c.enemies.push_back(std::make_unique<Boss>(p,Vector2Add(p,{25,0})));
    Sword sword;
    sword.attack(p,{1,0},c,s);
    check(c.slashArc==150 && c.slashRadius==165 && c.enemies[0]->hp==1600-58,"heavy blade attack");
    Bow bow;
    bow.attack(p,{1,0},c,s);
    check(c.arrows.size()==5 && near(s.ranged().interval,.43f),"five arrows");
    for (int i=0;i<5;++i) {
        auto a=c.arrows.at(i);
        float angle=i<3 ? (i-1)*8.f : (i==3 ? -16.f : 16.f)/1.12f;
        check(near(std::atan2(a.direction.y,a.direction.x)*RAD2DEG,angle) &&
              a.damage==(i<3 ? 23 : 13) && a.speed==660,"native and bonus arrows");
    }
    c.update(.01f,player);
    check(c.enemies[0]->hp==1600-58-95 && c.arrows.empty(),"five point blank hits");
    s.apply(U::Spread);
    bow.tick(1);
    bow.attack(p,{1,0},c,s);
    float first=c.arrows.back().direction.y;
    c.arrows.clear();
    bow.tick(1);
    bow.attack(p,{1,0},c,s);
    check(first*c.arrows.back().direction.y<0,"odd extra switches sides");
    s.apply(U::Spread);
    c.arrows.clear();
    bow.tick(1);
    bow.attack(p,{1,0},c,s);
    check(c.arrows.size()==7,"no five arrow cap");
}

void rapidFire() {
    for (int fps : {30,60,144}) {
        Player p;
        Combat c;
        p.switchWeapon();
        for (int i=0;i<100;++i) p.upgrade(U::Haste);
        for (int i=0;i<fps;++i) {
            p.update(1.f/fps,{},{900,420},false);
            p.attack(c);
        }
        check(c.arrows.size()==1+int((fps-1.)/fps*16/.35),"held attack keeps fractional time");
        for (int i=0;i<fps;++i) p.update(1.f/fps,{},{900,420},false);
        auto count=c.arrows.size();
        p.attack(c);
        check(c.arrows.size()==count+1,"idle does not bank shots");
    }
}

void press(Room& g,Vector2 pos) {
    g.player.enterRoom(pos,false);
    for (bool down : {false,true}) g.update(0,{},{},false,false,false,true,down);
}

void collection() {
    Room g(42);
    g.start();
    auto& p=g.player;
    auto input=[&](bool q,bool c,bool attack=false,bool roll=false) {
        g.update(0,{},{900,420},roll,q,attack,true,false,false,c);
    };
    input(false,true);
    check(p.activeId()==W::Rapier && p.cursor(false)==0,"single C");
    p.upgrade(U::Scythe);
    p.upgrade(U::Crossbow);
    p.upgrade(U::ThousandEyes);
    input(false,true);
    input(true,false);
    input(false,true);
    check(p.activeId()==W::Rapier,"start sequence");
    for (auto expected : {W::Scythe,W::BoneBow,W::Crossbow,W::ThousandEyes,W::Scythe,W::ThousandEyes,W::BoneBow}) {
        bool q=Balance::baseWeapon(expected).ranged()!=p.usingBow();
        input(q,!q);
        check(p.activeId()==expected,"independent Q/C sequence");
    }
    input(true,true,true);
    check(p.activeId()==W::Scythe && g.combat.slashArc==160,"Q wins before attack");
    input(false,true,true);
    check(p.activeId()==W::Rapier && g.combat.slashArc==160,"C cannot clear shared interval");
    p.upgrade(U::HeavyBlade);
    for (int i=0;i<20;++i) check(p.upgrade(U::Scythe),"duplicate pickup");
    check(p.collection(false).size()==23 && p.collection(false)[2].type==W::HeavyBlade,
          "unlimited ordinary after elite");
    for (std::size_t i=3;i<23;++i) {
        auto& item=p.collection(false)[i];
        check(item.number>p.collection(false)[i-1].number && item.level==0 &&
              item.weapon->remaining()==0,"distinct same-name instances");
    }
    check(near(p.collection(false)[1].weapon->remaining(),.68f),"original cooldown after expansion");
    auto number=p.current(false).number;
    press(g,{1102,420});
    check(g.locked() && p.current(false).number==number && near(p.attackDelay(),.68f),"room inheritance");
    for (int i=0;i<14;++i) g.update(.05f,{},{900,420},false,false,false);
    input(true,false,true,true);
    check(p.rolling() && p.usingBow() && g.combat.arrows.empty(),"roll permits switch only");
    input(false,true,true);
    check(p.activeId()==W::Crossbow && g.combat.arrows.empty(),"cycle while rolling");
    for (auto state : {Screen::Paused,Screen::LevelUp,Screen::Chest,Screen::Reward,Screen::Descending,
                       Screen::Defeat,Screen::Victory,Screen::Title}) {
        g.screen=state;
        input(true,false);
        input(false,true);
        check(p.activeId()==W::Crossbow && p.cursor(true)==1,"no input outside play");
    }
    g.start();
    check(p.collection(false).size()==1 && p.collection(true).size()==1 && p.current(false).number==1 &&
          p.current(true).number==2 && p.activeId()==W::Rapier && !p.attackDelay(),"new run resets collection");
    input(true,true);
    p.upgrade(U::Crossbow);
    input(false,true,true);
    check(p.activeId()==W::BoneBow && g.combat.arrows.at(0).damage==18,"C before attack");
}

Enemy& stationary(Combat& c,Vector2 point) {
    auto& enemy=*c.enemies.emplace_back(std::make_unique<Chaser>(point,trainingTarget));
    enemy.phase=Phase::Recover;
    enemy.timer=100;
    return enemy;
}

void projectiles() {
    RunStats s;
    Player p;
    s.equip(W::PoisonBow);
    {
        Combat c;
        auto& e=stationary(c,{620,420});
        p.upgrade(U::PoisonBow);
        p.attack(c);
        int direct=c.arrows.at(0).damage;
        p.cycleWeapon();
        c.update(.1f,p);
        check(p.activeId()==W::BoneBow && e.hp==90-direct && e.poisons.size()==1,"poison survives swap in flight");
        for (int tick=1;tick<=6;++tick) {
            c.update(.5f,p);
            check(e.hp==90-direct-5*tick,"each poison tick including 3s");
        }
        c.update(.5f,p);
        check(e.hp==90-direct-30 && e.poisons.empty(),"poison expires");
    }
    {
        Combat c;
        auto& e=stationary(c,{200,420});
        auto shoot=[&](int instance) {
            Bow(instance).attack(e.center,{1,0},c,s);
            c.update(0,p);
        };
        shoot(7);
        c.update(.4f,p);
        shoot(7);
        check(e.hp==58 && e.poisons.size()==1 && near(float(e.poisons[0].remaining),3),"refresh duration only");
        c.update(.1f,p);
        check(e.hp==53,"refresh keeps tick time");
        shoot(8);
        c.update(.5f,p);
        check(e.hp==27 && e.poisons.size()==2,"independent instances");
    }
    {
        Combat c;
        auto& e=stationary(c,{200,420});
        RunStats extra=s;
        extra.apply(U::Spread);
        extra.apply(U::Corrosion);
        Bow(2).attack(e.center,{1,0},c,extra);
        check(c.arrows.at(1).poison==3 && c.arrows.at(1).effects.corrosion==1,"extra arrow scaling");
        c.update(0,p);
        c.update(.5f,p);
        check(e.poisons.size()==1 && e.hp==90-16-9-5-2,"stronger poison and independent corrosion");
    }
    s.equip(W::BlastCrossbow);
    {
        Combat c;
        auto& edge=stationary(c,{200,565});
        auto& outside=stationary(c,{200,566});
        auto& center=stationary(c,{200,420});
        RunStats blast=s;
        blast.apply(U::Corrosion);
        Bow().attack({100,420},{1,0},c,blast);
        c.update(.2f,p);
        check(center.hp==44 && edge.hp==65 && outside.hp==90,"blast 46/25/0");
        check(center.corrosion.damage && !edge.corrosion.damage && c.blasts.size()==1,"no splash proc");
        Bow().attack({1100,420},{1,0},c,s);
        c.update(.35f,p);
        check(c.arrows.empty() && c.blasts.empty(),"wall does not explode");
    }
    {
        Combat c;
        RunStats extra=s;
        extra.apply(U::Spread);
        auto& center=stationary(c,{200,420});
        auto& other=stationary(c,{200,520});
        Bow().attack(center.center,{1,0},c,extra);
        c.update(0,p);
        check(center.hp==90-46-25 && other.hp==90-25-14,"extra bolt scales splash once");
    }
    s.equip(W::Ricochet);
    {
        Combat c;
        auto& e=stationary(c,{1070,420});
        Bow().attack({1000,420},{1,0},c,s);
        c.update(.1f,p);
        c.update(.01f,p);
        check(e.hp==71,"no duplicate on same segment");
        c.update(.1f,p);
        check(e.hp==55 && near(c.arrows.at(0).tip.x,1076.2f),"return hit and remaining distance");
        c.update(2.75f,p);
        check(e.hp==41 && c.arrows.at(0).bounces==0,"third segment after two seconds");
        c.update(.3f,p);
        check(c.arrows.empty(),"third wall destroys");
    }
    {
        Combat c;
        RunStats boosted=s;
        for (int i=0;i<4;++i) boosted.apply(U::Damage);
        Bow().attack({1000,420},{1,0},c,boosted);
        c.update(1.6f,p);
        check(c.arrows.at(0).damage==25 && near(c.arrows[0].tip.x,8),"35 x 0.85 squared before rounding");
    }
    {
        Combat c;
        Bow().attack({1090,800},{.6f,.8f},c,s);
        c.update(.1f,p);
        const auto& a=c.arrows.at(0);
        check(a.bounces==1 && a.direction.x<0 && a.direction.y<0 &&
              near(a.tip.x,1103.2f) && near(a.tip.y,817.6f),"corner reverses both axes once");
    }
}

void specialWeapons() {
    Player p;
    const Vector2 origin{560,420}, right{1,0};
    {
        Combat c;
        RunStats s;
        s.equip(W::HolySword);
        s.apply(U::Spread);
        s.apply(U::Corrosion);
        auto& far=stationary(c,{800,420});
        auto& beyond=stationary(c,{1054,420});
        auto& flank=stationary(c,{780,492});
        auto& tangent=stationary(c,{780,325});
        auto& outside=stationary(c,{780,516});
        Sword().attack(origin,right,c,s);
        check(c.arrows.size()==1 && far.hp==90,"one wave on miss despite spread");
        s.equip(W::Spear);
        p.update(.01f,{}, {100,420},false);
        c.update(.4f,p);
        check(far.hp==69 && !far.corrosion.damage && near(c.arrows.at(0).tip.x,808),"wave keeps aim and no status");
        c.update(.4f,p);
        check(flank.hp==69 && tangent.hp==69 && outside.hp==90,"144 wide sweep plus enemy radius");
        check(near(c.arrows.at(0).tip.x,1056) && far.hp==69 && beyond.hp==69,"pierce beyond 470 without duplicate hits");
        c.update(.1f,p);
        check(near(c.arrows.at(0).tip.x,1118) && beyond.hp==69,"wave survives until wall");
        c.update(.01f,p);
        check(c.arrows.empty(),"wave ends at wall");
        s.equip(W::HolySword);
        auto& close=stationary(c,{570,420});
        Sword().attack(origin,right,c,s);
        c.update(0,p);
        check(close.hp==37 && close.corrosion.damage==2,"sword and wave 32+21");
    }
    {
        Combat c;
        RunStats s;
        s.equip(W::BellHammer);
        auto& far=stationary(c,{670,420});
        auto& close=stationary(c,{610,420});
        auto& edge=stationary(c,{472,420});
        auto& flank=stationary(c,{660,575});
        auto& rim=stationary(c,{815,420});
        auto& outside=stationary(c,{660,576});
        Sword().attack(origin,right,c,s);
        check(c.blasts.size()==1 && c.blasts[0].center.x==660 && c.blasts[0].radius==155 &&
              flank.hp==28 && rim.hp==28 && outside.hp==90,"offset disk includes exact boundary");
        check(c.pending.size()==1 && near(c.pending[0].origin.x,587),"nearest hammer contact");
        c.update(.29f,p);
        check(far.hp==28 && close.hp==28 && edge.hp==90,"shock waits");
        c.update(.01f,p);
        check(!far.hp && !close.hp && edge.hp==62 && c.pending.empty() &&
              c.blasts.back().source==DamageSource::Shock,"one shock");
        c.update(.4f,p);
        check(c.blasts.empty() && edge.hp==62,"waves fade without extra damage");
        Combat miss;
        stationary(miss,{800,420});
        Sword().attack(origin,{-1,0},miss,s);
        check(miss.pending.empty() && miss.blasts.size()==1 && miss.blasts[0].center.x==460,
              "hammer miss still emits impact but no aftershock");
        s.apply(U::Reach);
        auto& extended=stationary(miss,{729,320});
        Sword().attack(origin,{0,-1},miss,s);
        check(extended.hp==28 && miss.slashOrigin.y==320 && miss.slashRadius==169,
              "reach expands disk without moving its center");
    }
    {
        Combat c;
        RunStats s;
        s.equip(W::TwinBlades);
        s.apply(U::Corrosion);
        auto& e=stationary(c,{620,420});
        auto& late=stationary(c,{420,420});
        Sword().attack(origin,right,c,s);
        s.equip(W::Spear);
        s.apply(U::Damage);
        p.enterRoom({200,420},false);
        c.update(.11f,p);
        check(e.hp==73 && late.hp==90,"initial blades");
        late.center={630,420};
        c.update(.01f,p);
        check(e.hp==61 && late.hp==78 && late.corrosion.damage==2 && c.reverseSlash &&
              near(c.slashOrigin.x,560) && c.pending.empty(),"echo uses original pose and stats against current enemies");
        p.enterRoom(origin,false);
    }
    {
        Combat c;
        RunStats s;
        s.equip(W::Spear);
        s.apply(U::Reach);
        float boundary=s.melee().reach*.7f;
        auto& base=stationary(c,{boundary,420});
        auto& tip=stationary(c,{boundary+.01f,420});
        auto& outside=stationary(c,{250,420});
        Sword().attack({0,420},right,c,s);
        check(base.hp==51 && tip.hp==31 && outside.hp==90,"spear strictly beyond 70 percent of current reach");
    }
    {
        Combat c;
        RunStats s;
        s.equip(W::SoulWheel);
        auto& e=stationary(c,{700,420});
        Bow().attack(origin,right,c,s);
        c.update(.25f,p);
        c.update(.02f,p);
        check(e.hp==65,"outbound once");
        c.update(.5f,p);
        check(e.hp==40 && c.arrows.at(0).returning && near(c.arrows[0].tip.x,721.1f),"return once with leftover movement");
        c.update(.4f,p);
        check(e.hp==40 && c.arrows.empty(),"wheel caught");
        Bow().attack({1100,420},right,c,s);
        c.update(.1f,p);
        check(c.arrows.at(0).returning && near(c.arrows[0].tip.x,1083),"early wall turnaround");
        p.enterRoom({980,620},false);
        c.update(.1f,p);
        check(c.arrows[0].direction.y>0,"wheel steers toward moving player");
        for (int i=0;i<30 && !c.arrows.empty();++i) {
            p.enterRoom({c.arrows[0].tip.x>560 ? 50.f : 1070.f,420},false);
            c.update(.1f,p);
        }
        check(c.arrows.empty(),"return timeout");
    }
    {
        Room g(18);
        g.start();
        press(g,{1102,420});
        g.player.upgrade(U::TwinBlades);
        g.player.attack(g.combat);
        check(!g.combat.pending.empty(),"echo queued");
        for (auto& e:g.combat.enemies) e->takeDamage(999);
        g.update(0,{},{},false,false,false);
        check(g.combat.pending.empty() && !g.locked(),"clear discards pending hits");
        RunStats s;
        s.equip(W::TwinBlades);
        Sword().attack(origin,right,g.combat,s);
        g.start();
        check(g.combat.pending.empty(),"restart discards pending hits");
    }
}

void mastery() {
    for (const auto& base:Balance::weapons) {
        Player p;
        auto id=base.id;
        if (id==W::BoneBow) p.switchWeapon();
        for (auto reward:Balance::chestGear)
            if (weaponReward(reward)==id) p.upgrade(reward);
        if (id==W::HeavyBlade) p.upgrade(U::HeavyBlade);
        if (id==W::ThousandEyes) p.upgrade(U::ThousandEyes);
        check(p.activeId()==id,"weapon reachable");
        const auto& item=p.current(base.ranged());
        for (int n:{0,1,3}) {
            auto preview=p.attributes().effective(id,n);
            int before=item.level;
            if (n>before) check(p.specialize(item.number,n-before),"mastery applied");
            auto stats=p.attributes();
            Combat c;
            auto& target=stationary(c,{620,420});
            if (id==W::Spear) target.center.x=560+preview.reach*.9f;
            item.weapon->tick(2);
            item.weapon->attack(p.position(),{1,0},c,stats);
            check(near(item.weapon->remaining(),preview.interval) && item.level==n,"preview interval and level");
            if (base.ranged()) {
                const auto& shot=c.arrows.at(0);
                check(shot.damage==preview.damage && near(shot.speed,preview.speed) &&
                      int(c.arrows.size())==preview.native,"projectile matches preview");
            } else {
                int damage=id==W::Spear ? int(std::round(preview.damage*preview.multiplier)) : preview.damage;
                check(near(c.slashRadius,preview.reach) && target.hp==std::max(0,90-damage),"melee matches preview");
            }
            switch (id) {
            case W::Rapier: check(preview.damage==30+6*n && preview.reach==125+5*n,"rapier"); break;
            case W::Scythe: check(preview.damage==44+5*n && preview.reach==155+12*n,"scythe"); break;
            case W::HeavyBlade: check(preview.damage==58+12*n,"heavy"); break;
            case W::BoneBow: check(preview.damage==18+5*n && preview.speed==600+60*n,"bone"); break;
            case W::Crossbow:
                check(preview.damage==14+3*n && near(preview.interval,.23f/(1+.08f*n)),"crossbow"); break;
            case W::ThousandEyes:
                check(preview.native==3+n && c.arrows.back().damage==23,"full strength native arrows"); break;
            case W::PoisonBow:
                c.update(.1f,p);
                check(target.poisons.at(0).damage==5+2*n && target.poisons[0].remaining==3+.5*n,"poison");
                break;
            case W::BlastCrossbow:
                c.update(.1f,p);
                check(preview.damage==46+8*n && c.blasts.at(0).radius==145+22*n,"blast"); break;
            case W::HolySword:
                check(c.arrows.at(0).damage==std::round(32*(65+15*n)/100.),"holy wave"); break;
            case W::Ricochet: check(c.arrows.at(0).bounces==2+n,"ricochet"); break;
            case W::BellHammer:
                check(c.pending.at(0).reach==115+20*n &&
                      c.pending[0].damage==std::round(62*(45+10*n)/100.),"shock"); break;
            case W::TwinBlades:
                check(c.pending.at(0).damage==std::round(17*(70+20*n)/100.),"echo"); break;
            case W::Spear:
                check(preview.reach==235+16*n && near(float(preview.multiplier),1.5f+.15f*n),"tip"); break;
            case W::SoulWheel:
                c.update(1.1f,p);
                check(target.hp==65-std::round(25*(1+.25*n)),"return multiplier only"); break;
            }
        }
    }
    RunStats s;
    s.equip(W::ThousandEyes,24);
    s.apply(U::Spread);
    Combat c;
    Bow().attack({560,420},{1,0},c,s);
    check(c.arrows.size()==28 && c.arrows[26].damage==23 && c.arrows[27].damage==13 &&
          c.arrows[0].direction.x>0 && c.arrows[27].direction.y<c.arrows[0].direction.y,"large native fan and spread");
    s.equip(W::Crossbow,3);
    s.apply(U::Haste);
    check(near(s.ranged().interval,.23f/1.39f),"haste plus mastery");
}

void chests() {
    std::set<U> found;
    for (int seed=0;seed<100;++seed) {
        Room g(seed);
        g.start();
        press(g,{1102,420});
        for (auto& e:g.combat.enemies) e->takeDamage(999);
        g.update(0,{},{},false,false,false);
        press(g,{560,18});
        g.player.upgrade(U::Damage);
        g.player.upgrade(U::Whetstone);
        g.player.upgrade(U::Frenzy);
        if (seed==0) g.player.upgrade(U::HolySword);
        if (seed==1) g.player.upgrade(U::PoisonBow);
        if (seed<2) g.player.cycleWeapon();
        if (seed>2) g.floorNumber=2;
        auto original=g.player.attributes();
        press(g,Balance::playerSpawn);
        auto choices=g.offers();
        check(choices.size()==3 && !weaponReward(choices[0]) && choices[0]!=U::Heart &&
              !Balance::baseWeapon(weaponReward(choices[1]).value()).ranged() &&
              Balance::baseWeapon(weaponReward(choices[2]).value()).ranged(),"three chest slots");
        if (seed==0) check(choices[1]!=U::HolySword,"stored sword excluded");
        if (seed==1) check(choices[2]!=U::PoisonBow,"stored bow excluded");
        found.insert(choices[1]);
        found.insert(choices[2]);
        int slot=1+seed%2;
        auto acquired=*weaponReward(choices[slot]);
        bool melee=slot==1;
        auto preview=original;
        check(preview.apply(choices[slot]),"valid swap");
        g.pauseOrResume();
        const auto& actual=g.player.attributes();
        check(actual.meleeId==original.meleeId && actual.rangedId==original.rangedId,"cancel keeps both");
        press(g,Balance::playerSpawn);
        check(g.offers()==choices,"reopen same");
        g.choose(slot);
        check(g.currentRoom().claimed && actual.meleeId==preview.meleeId &&
              actual.rangedId==preview.rangedId && actual.melee().damage==preview.melee().damage &&
              actual.ranged().damage==preview.ranged().damage && actual.potions==1,"preview matches");
        check(melee ? actual.rangedId==original.rangedId : actual.meleeId==original.meleeId,"other slot");
        check(g.player.activeId()==acquired,"equip immediately");
        g.player.switchWeapon();
        check(g.player.activeId()==(melee ? actual.rangedId : actual.meleeId),"Q other memory");
        g.player.switchWeapon();
        check(g.player.activeId()==acquired,"Q return");
        g.player.cycleWeapon();
        check(g.player.activeId()==(melee ? W::Rapier : W::BoneBow),"original retained");
    }
    check(found==std::set<U>(Balance::chestGear.begin(),Balance::chestGear.end()),"ordinary weapon pool");
}
}

int main() {
    try {
        collection();
        rapidFire();
        gear();
        fight();
        elite();
        projectiles();
        specialWeapons();
        mastery();
        chests();
        std::cout << "weapons checks=" << checks << " failures=0\n";
    } catch (const std::exception& error) {
        std::cerr << "After " << checks << " checks: " << error.what() << '\n';
        return 1;
    }
}
