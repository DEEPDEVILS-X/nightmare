#include "Player.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

using namespace Balance;

namespace {
struct HitRules { bool critical, leech, corrode, burst; };
constexpr HitRules rules(DamageSource source) {
    switch (source) {
    case DamageSource::Direct: return {true,true,true,true};
    case DamageSource::Wave:
    case DamageSource::Shock:
    case DamageSource::Poison:
    case DamageSource::Splash:
    case DamageSource::Soul:
    case DamageSource::Bell:
    case DamageSource::Corrosion: return {false,false,false,true};
    case DamageSource::BloodBurst: return {false,false,false,false};
    }
    return {};
}

int rounded(double value) {
    return int(std::round(std::min(value,double(std::numeric_limits<int>::max()))));
}

// One snapshot per swing or volley, before any healing changes the HP threshold.
struct Strike {
    double power;
    int leech, corrosion;
    Strike(const RunStats& s,int base,int roll)
        : power(rules(DamageSource::Direct).critical ? s.directPower(base,roll) : base),
          leech(s.leechPercent()),corrosion(s.corrosionDamage()) {}
    HitEffects effects(double ratio=1) const { return {leech,rounded(corrosion*ratio)}; }
};

DamageResult hit(Enemy& enemy,RunStats& stats,DamageSource source,int damage,
                 HitEffects effects={},UnitId attacker=playerId) {
    auto result=enemy.takeDamage(damage,attacker);
    if (!result.lostHp) return result;
    auto policy=rules(source);
    if (result.killed) enemy.canBurst=policy.burst;
    if (policy.leech) stats.leech(result.lostHp,effects.leechPercent);
    if (policy.corrode && !result.killed && effects.corrosion>0) {
        auto& dot=enemy.corrosion;
        if (!dot.damage) dot.nextTick=.5;
        dot.damage=std::max(dot.damage,effects.corrosion);
        dot.remaining=2;
    }
    return result;
}

void tickPoison(Enemy& enemy,RunStats& stats,float dt) {
    for (auto it=enemy.poisons.begin();it!=enemy.poisons.end() && enemy.hp;) {
        it->nextTick-=std::min(double(dt),it->remaining);
        it->remaining-=dt;
        while (it->nextTick<=1e-6 && enemy.hp) {
            hit(enemy,stats,DamageSource::Poison,it->damage);
            it->nextTick+=poisonPeriod;
        }
        if (it->remaining<=1e-6) it=enemy.poisons.erase(it);
        else ++it;
    }
}

void tickCorrosion(Enemy& enemy,RunStats& stats,float dt) {
    auto& dot=enemy.corrosion;
    if (!dot.damage || !enemy.hp) return;
    dot.nextTick-=std::min(double(dt),dot.remaining);
    dot.remaining-=dt;
    while (dot.nextTick<=1e-6 && enemy.hp>0) {
        hit(enemy,stats,DamageSource::Corrosion,dot.damage);
        dot.nextTick+=.5;
    }
    if (dot.remaining<=1e-6) dot={};
}
}

void Combat::resolveBursts(Player& player) {
    auto& stats=player.stats;
    int damage=stats.burstDamage();
    if (!damage) return;
    double radius=stats.burstRadius();
    // Freeze the initial wave. Victims of these blasts never start another wave.
    std::vector<Vector2> origins;
    for (auto& e : enemies) {
        if (e->hp || !e->canBurst) continue;
        origins.push_back(e->center);
        e->canBurst=false;
    }
    for (auto origin : origins) {
        blasts.push_back({origin,float(radius),DamageSource::BloodBurst});
        for (auto& target : enemies)
            if (target->hp && Vector2DistanceSqr(origin,target->center)<=radius*radius)
                hit(*target,stats,DamageSource::BloodBurst,damage);
    }
}

void Weapon::tick(float dt) {
    cooldown = std::max(0.0f, cooldown - dt);
    if (dt>0 && cooldown < 0.000001f) cooldown = 0;
}

static void swing(Combat& combat,RunStats& stats,WeaponId id,Vector2 origin,Vector2 aim,
                  float reach,float angle,double power,HitEffects effects,bool echo=false,
                  double multiplier=1,float area=0) {
    combat.slashWeapon=id;
    combat.reverseSlash=echo;
    combat.slashArc=angle;
    const bool hammer=id==WeaponId::BellHammer;
    const Vector2 center=hammer ? Vector2Add(origin,Vector2Scale(aim,hammerOffset)) : origin;
    combat.slashOrigin=center;
    if (hammer) combat.blasts.push_back({center,reach,DamageSource::Direct});
    combat.slashRadius=reach;
    combat.slashAngle=std::atan2(aim.y,aim.x)*RAD2DEG;
    combat.slashLeft=slashDuration;
    combat.slashContacts.clear();
    float nearest=std::numeric_limits<float>::infinity();
    Vector2 impactPoint{};
    for (auto& target : combat.enemies) {
        Vector2 offset=Vector2Subtract(target->center,origin);
        float distance=Vector2Length(offset);
        if (hammer) {
            if (Vector2DistanceSqr(target->center,center)>reach*reach) continue;
        } else if (distance>reach || Vector2DotProduct(aim,offset)<distance*std::cos(angle*.5f*DEG2RAD)) continue;
        bool tip=id==WeaponId::Spear && distance>reach*tipThreshold;
        int damage=rounded(power*(tip ? multiplier : 1));
        if (!hit(*target,stats,DamageSource::Direct,damage,effects).lostHp) continue;
        Vector2 normal=distance>0 ? Vector2Normalize(offset) : aim;
        Vector2 contact=Vector2Subtract(target->center,Vector2Scale(normal,target->hitRadius));
        combat.slashContacts.push_back(contact);
        if (!hammer) continue;
        float d=Vector2DistanceSqr(origin,contact);
        if (d<nearest) {
            nearest=d;
            impactPoint=contact;
        }
    }
    if (hammer && !combat.slashContacts.empty())
        combat.pending.push_back({id,impactPoint,{},shockDelay,area,360,rounded(power*multiplier),{}});
}

void Sword::attack(Vector2 origin,Vector2 aim,Combat& combat,RunStats& stats,int roll) {
    if (cooldown>0) return;
    const auto w=stats.melee();
    cooldown=w.interval;
    const Strike strike(stats,w.damage,roll);
    swing(combat,stats,w.id,origin,aim,w.reach,w.angle,strike.power,strike.effects(),false,w.multiplier,w.area);
    if (w.id==WeaponId::HolySword) {
        Arrow wave{origin,aim,rounded(strike.power*w.multiplier),waveSpeed};
        wave.weapon=w.id;
        combat.arrows.push_back(std::move(wave));
    } else if (w.id==WeaponId::TwinBlades) {
        combat.pending.push_back({w.id,origin,aim,echoDelay,w.reach,w.angle,
                                  rounded(strike.power*w.multiplier),strike.effects()});
    }
}

static void advanceStrikes(Combat& combat,RunStats& stats,float dt) {
    for (auto it=combat.pending.begin();it!=combat.pending.end();) {
        it->delay-=dt;
        if (it->delay>1e-6f) { ++it; continue; }
        if (it->weapon==WeaponId::BellHammer) {
            combat.blasts.push_back({it->origin,it->reach,DamageSource::Shock});
            for (auto& e:combat.enemies)
                if (Vector2DistanceSqr(e->center,it->origin)<=it->reach*it->reach)
                    hit(*e,stats,DamageSource::Shock,it->damage);
        } else {
            swing(combat,stats,it->weapon,it->origin,it->aim,it->reach,it->angle,it->damage,it->effects,true);
        }
        it=combat.pending.erase(it);
    }
}

void Bow::attack(Vector2 origin, Vector2 aim, Combat& combat, RunStats& stats,int roll) {
    if (cooldown > 0) return;
    const auto weapon = stats.ranged();
    cooldown = weapon.interval;
    const Strike strike(stats,weapon.damage,roll);
    const int native=weapon.native;
    auto fire=[&](float degrees,double ratio) {
        combat.arrows.push_back({origin,Vector2Rotate(aim,degrees*DEG2RAD),rounded(strike.power*ratio),weapon.speed,playerId,strike.effects(ratio)});
        auto& arrow=combat.arrows.back();
        arrow.weapon=weapon.id;
        arrow.instance=instance;
        arrow.power=strike.power*ratio;
        arrow.poison=rounded(weapon.poison*ratio);
        arrow.poisonTime=weapon.duration;
        arrow.blastRadius=weapon.area;
        arrow.returnRatio=weapon.multiplier;
        if (weapon.id==WeaponId::SoulWheel) arrow.distanceLeft=wheelRange;
        arrow.bounces=weapon.bounces;
    };
    auto spread=[](float k) {
        return arrowSpacing*k/(1+.12f*std::max(0.f,std::abs(k)-1));
    };
    for (int i=0;i<native;++i) fire(spread(i-(native-1)*.5f),1);
    const int extra=weapon.arrows-native;
    for (int i=0;i<extra;++i) {
        float angle=spread((native+1.f)*.5f+i/2);
        bool left=(i%2==0);
        if (i==extra-1 && extra%2) {
            left=extraLeft;
            extraLeft=!extraLeft;
        }
        fire(left ? -angle : angle,extraArrowRatio);
    }
}

Enemy* Combat::living(UnitId id) const {
    for (auto& e : enemies)
        if (e->id==id && e->hp>0) return e.get();
    return nullptr;
}

static bool nearer(Vector2 origin,const Enemy* a,const Enemy* b) {
    float da=Vector2DistanceSqr(origin,a->center), db=Vector2DistanceSqr(origin,b->center);
    return da==db ? a->id<b->id : da<db;
}

void Combat::triggerPassives(float dt,Player& player) {
    if (std::none_of(enemies.begin(),enemies.end(),[](const auto& e){return e->hp>0;})) return;
    auto& stats=player.stats;
    auto origin=player.position();
    if (player.due(Upgrade::Mirror,dt)) ++player.mirrorCharges;
    if (player.due(Upgrade::Bell,dt)) {
        float bellRadius=float(stats.bellRadius());
        blasts.push_back({origin,bellRadius,DamageSource::Bell});
        for (auto& e : enemies)
            if (e->hp && Vector2DistanceSqr(origin,e->center)<=bellRadius*bellRadius)
                hit(*e,stats,DamageSource::Bell,stats.bellDamage());
    }
    if (!player.due(Upgrade::Soul,dt)) return;
    std::vector<const Enemy*> targets;
    for (auto& e : enemies) if (e->hp>0) targets.push_back(e.get());
    if (targets.empty()) return;
    std::sort(targets.begin(),targets.end(),[origin](auto a,auto b){ return nearer(origin,a,b); });
    int count=stats.layers(Upgrade::Soul);
    for (int i=0;i<count;++i) {
        const auto& target=*targets[i%targets.size()];
        Vector2 dir=Vector2Normalize(Vector2Subtract(target.center,origin));
        if (!dir.x && !dir.y) dir=player.facing();
        arrows.push_back({origin,dir,soulDamage,soulSpeed,playerId,{},target.id,soulLifetime});
    }
}

static bool steer(Arrow& arrow,Combat& combat,float dt) {
    auto* target=combat.living(arrow.target);
    if (!target) {
        for (auto& e : combat.enemies)
            if (e->hp && (!target || nearer(arrow.tip,e.get(),target))) target=e.get();
        if (!target) return false;
        arrow.target=target->id;
    }
    auto offset=Vector2Subtract(target->center,arrow.tip);
    float turn=Vector2Angle(arrow.direction,offset);
    float limit=soulTurn*DEG2RAD*dt;
    arrow.direction=Vector2Rotate(arrow.direction,std::clamp(turn,-limit,limit));
    return true;
}

static void impact(Arrow& arrow,Enemy& target,Combat& combat,RunStats& stats) {
    auto source=arrow.target ? DamageSource::Soul :
                arrow.weapon==WeaponId::HolySword ? DamageSource::Wave : DamageSource::Direct;
    auto result=hit(target,stats,source,arrow.damage,arrow.effects,arrow.attacker);
    if (!result.lostHp) return;
    if (arrow.poison && !result.killed) {
        for (auto& dot:target.poisons) {
            if (dot.instance!=arrow.instance) continue;
            dot.remaining=arrow.poisonTime;
            dot.damage=std::max(dot.damage,arrow.poison);
            return;
        }
        target.poisons.push_back({arrow.instance,arrow.poison,arrow.poisonTime,poisonPeriod});
    } else if (arrow.weapon==WeaponId::BlastCrossbow) {
        combat.blasts.push_back({target.center,arrow.blastRadius,DamageSource::Splash});
        for (auto& other:combat.enemies)
            if (other->id!=target.id && other->hp &&
                Vector2DistanceSqr(target.center,other->center)<=arrow.blastRadius*arrow.blastRadius)
                hit(*other,stats,DamageSource::Splash,rounded(arrow.power*splashRatio));
    }
}

// Sweep the wave's transverse segment. Ordinary arrows use a zero-width tip.
static Enemy* nearestHit(const Arrow& arrow,float& distance,const Combat& combat) {
    Enemy* first=nullptr;
    for (auto& target:combat.enemies) {
        if (!target->hp || std::find(arrow.segmentHits.begin(),arrow.segmentHits.end(),target->id)
                           !=arrow.segmentHits.end()) continue;
        Vector2 delta=Vector2Subtract(target->center,arrow.tip);
        float along=Vector2DotProduct(delta,arrow.direction);
        float side=std::abs(delta.x*arrow.direction.y-delta.y*arrow.direction.x);
        if (arrow.weapon==WeaponId::HolySword) side=std::max(0.f,side-waveHalfWidth);
        if (side>target->hitRadius) continue;
        float halfChord=std::sqrt(target->hitRadius*target->hitRadius-side*side);
        if (along+halfChord<0) continue;
        float entry=std::max(0.f,along-halfChord);
        if (entry<distance || (entry==distance && (!first || target->id<first->id))) {
            distance=entry;
            first=target.get();
        }
    }
    return first;
}

static float wallDistance(float pos,float dir,float low,float high) {
    if (dir==0) return std::numeric_limits<float>::infinity();
    return std::max(0.f,((dir>0 ? high : low)-pos)/dir);
}

static bool advanceArrow(Arrow& a,float remaining,Combat& combat,RunStats& stats,Vector2 player) {
    const bool wheel=a.weapon==WeaponId::SoulWheel;
    const bool wave=a.weapon==WeaponId::HolySword;
    for (;;) {
        if (a.returning) {
            Vector2 toPlayer=Vector2Subtract(player,a.tip);
            float distance=Vector2Length(toPlayer);
            if (distance<=.0001f || a.lifetime<=1e-7) return true;
            a.direction=Vector2Scale(toPlayer,1/distance);
            a.distanceLeft=std::min(distance,float(a.lifetime*a.speed));
        }
        float dx=wallDistance(a.tip.x,a.direction.x,room.x,room.x+room.width);
        float dy=wallDistance(a.tip.y,a.direction.y,room.y,room.y+room.height);
        float wall=std::min(dx,dy);
        float limit=wheel ? std::min(wall,a.distanceLeft) : wall;
        float step=std::min(remaining,limit);
        auto* enemy=nearestHit(a,step,combat);
        a.tip=Vector2Add(a.tip,Vector2Scale(a.direction,step));
        remaining-=step;
        if (wheel) a.distanceLeft-=step;
        if (a.returning) a.lifetime-=double(step)/a.speed;
        if (enemy) {
            impact(a,*enemy,combat,stats);
            if (!wheel && !wave && a.weapon!=WeaponId::Ricochet) return true;
            a.segmentHits.push_back(enemy->id);
            continue;
        }
        if (step<limit) return false;
        if (wheel && !a.returning) {
            a.returning=true;
            a.damage=rounded(a.power*a.returnRatio);
            a.lifetime=returnTimeout;
            a.segmentHits.clear();
            continue;
        }
        if (!a.bounces) return true;
        // An exact corner is one event even when both axes reverse.
        if (dx<=wall+.0001f) {
            a.tip.x=a.direction.x>0 ? room.x+room.width : room.x;
            a.direction.x=-a.direction.x;
        }
        if (dy<=wall+.0001f) {
            a.tip.y=a.direction.y>0 ? room.y+room.height : room.y;
            a.direction.y=-a.direction.y;
        }
        --a.bounces;
        a.segmentHits.clear();
        a.power*=bounceRatio;
        a.damage=rounded(a.power);
    }
}

void Combat::update(float dt, Player& player,bool locked) {
    for (auto& blast:blasts) blast.left-=dt;
    blasts.erase(std::remove_if(blasts.begin(),blasts.end(),
        [](const Blast& blast){ return blast.left<=0; }),blasts.end());
    const auto existing=arrows.size();
    if (locked) triggerPassives(dt,player);
    slashLeft = std::max(0.0f, slashLeft - dt);
    for (auto& enemy : enemies) {
        tickPoison(*enemy,player.stats,dt);
        tickCorrosion(*enemy,player.stats,dt);
        enemy->strikeLeft=std::max(0.f,enemy->strikeLeft-dt);
        enemy->flash = std::max(0.0f, enemy->flash - dt);
    }
    advanceStrikes(*this,player.stats,dt);
    std::size_t ordinal=0;
    for (auto it = arrows.begin(); it != arrows.end();) {
        // Newly fired seekers only travel the part of the frame after the five-second mark.
        float step=ordinal++<existing ? dt : float(player.progress[blessingIndex(Upgrade::Soul)]);
        if (it->target) {
            step=std::min(step,float(it->lifetime));
            if (!steer(*it,*this,step)) {
                it=arrows.erase(it);
                continue;
            }
            it->lifetime-=step;
        }
        if (advanceArrow(*it,it->speed*step,*this,player.stats,player.position()) || (it->target && it->lifetime<=1e-6))
            it=arrows.erase(it);
        else ++it;
    }

    // Hostile shots only collide with the player, never with enemies.
    for (auto it = shots.begin(); it != shots.end();) {
        Vector2 start=it->center;
        Vector2 travel=Vector2Scale(it->direction,it->speed*dt);
        it->center=Vector2Add(start,travel);
        Vector2 p=it->center;
        float lengthSq=Vector2LengthSqr(travel);
        float t=lengthSq>0 ? Vector2DotProduct(Vector2Subtract(player.position(),start),travel)/lengthSq : 0;
        Vector2 closest=Vector2Add(start,Vector2Scale(travel,std::clamp(t,0.f,1.f)));
        if (Vector2Distance(closest,player.position())<=radius+shotRadius) {
            player.takeHit(it->damage,it->attacker,living(it->attacker));
            it = shots.erase(it);
        } else if (p.x < room.x || p.x > room.x + room.width ||
                   p.y < room.y || p.y > room.y + room.height) {
            it = shots.erase(it);
        } else ++it;
    }
    for (auto& enemy : enemies) {
        if (enemy->hp > 0) enemy->update(dt, player, shots);
    }
    // Displace each live pair gradually, even if their centers coincide.
    if (locked && dt>0) for (std::size_t i=0;i<enemies.size();++i) {
        auto& a=*enemies[i];
        if (!a.hp) continue;
        for (std::size_t j=0;j<i;++j) {
            auto& b=*enemies[j];
            if (!b.hp) continue;
            auto delta=Vector2Subtract(a.center,b.center);
            float distance=Vector2Length(delta);
            float overlap=a.hitRadius+b.hitRadius-distance;
            if (overlap<=0) continue;
            auto direction=distance>0 ? Vector2Normalize(delta) : Vector2{1,0};
            auto push=Vector2Scale(direction,std::min(overlap*.5f,separationSpeed*dt));
            a.center=clampCenter(Vector2Add(a.center,push),a.hitRadius);
            b.center=clampCenter(Vector2Subtract(b.center,push),b.hitRadius);
        }
    }
}
