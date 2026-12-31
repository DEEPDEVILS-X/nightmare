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
    for (auto origin : origins)
        for (auto& target : enemies)
            if (target->hp && Vector2DistanceSqr(origin,target->center)<=radius*radius)
                hit(*target,stats,DamageSource::BloodBurst,damage);
}

void Weapon::tick(float dt) {
    cooldown = std::max(0.0f, cooldown - dt);
    if (dt>0 && cooldown < 0.000001f) cooldown = 0;
}

void Sword::attack(Vector2 origin, Vector2 aim, Combat& combat, RunStats& stats,int roll) {
    if (cooldown > 0) return;
    const auto weapon = stats.melee();
    cooldown = weapon.interval;
    const Strike strike(stats,weapon.damage,roll);
    combat.slashArc = weapon.angle;
    combat.slashOrigin = origin;
    combat.slashRadius = weapon.reach;
    combat.slashAngle = std::atan2(aim.y, aim.x) * RAD2DEG;
    combat.slashLeft = slashDuration;
    combat.slashContacts.clear();

    // Only test the target centers once, at the instant of the swing.
    for (auto& target : combat.enemies) {
        Vector2 offset = Vector2Subtract(target->center, origin);
        float distance = Vector2Length(offset);
        if (distance <= weapon.reach &&
            Vector2DotProduct(aim, offset) >= distance * std::cos(weapon.angle * 0.5f * DEG2RAD)) {
            if (!hit(*target,stats,DamageSource::Direct,rounded(strike.power),strike.effects()).lostHp) continue;
            // Keep a value, never a pointer to a target that may die this frame.
            Vector2 normal = distance > 0 ? Vector2Normalize(offset) : aim;
            combat.slashContacts.push_back(Vector2Subtract(target->center,
                Vector2Scale(normal, target->hitRadius)));
        }
    }
}

void Bow::attack(Vector2 origin, Vector2 aim, Combat& combat, RunStats& stats,int roll) {
    if (cooldown > 0) return;
    const auto weapon = stats.ranged();
    cooldown = weapon.interval;
    const Strike strike(stats,weapon.damage,roll);
    const int native=Balance::baseWeapon(weapon.id).arrows;
    auto fire=[&](float degrees,double ratio) {
        combat.arrows.push_back({origin,Vector2Rotate(aim,degrees*DEG2RAD),rounded(strike.power*ratio),weapon.speed,playerId,strike.effects(ratio)});
    };
    for (int i=0;i<native;++i) fire((i-(native-1)*.5f)*arrowSpacing,1);
    const int extra=weapon.arrows-native;
    for (int i=0;i<extra;++i) {
        int k=native/2+1+i/2;
        float angle=arrowSpacing*k/(1+.12f*(k-1));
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
        bellOrigin=origin;
        bellRadius=float(stats.bellRadius());
        bellFlash=.25f;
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

// Sweep the tip over this frame's entire path and take the nearest circle entry.
static bool advanceArrow(Arrow& arrow, float distance, Combat& combat, RunStats& stats) {
    Enemy* first = nullptr;
    float nearest = distance;
    for (auto& target : combat.enemies) {
        if (target->hp == 0) continue;
        Vector2 delta = Vector2Subtract(target->center, arrow.tip);
        float along = Vector2DotProduct(delta, arrow.direction);
        float side = delta.x * arrow.direction.y - delta.y * arrow.direction.x;
        if (std::abs(side) > target->hitRadius) continue;
        float halfChord = std::sqrt(target->hitRadius * target->hitRadius - side * side);
        if (along + halfChord < 0) continue;
        float entry = std::max(0.0f, along - halfChord);
        if (entry <= nearest) {
            first = target.get();
            nearest = entry;
        }
    }
    if (first) {
        hit(*first,stats,arrow.target ? DamageSource::Soul : DamageSource::Direct,arrow.damage,arrow.effects,arrow.attacker);
        return true;
    }
    arrow.tip = Vector2Add(arrow.tip, Vector2Scale(arrow.direction, distance));
    return arrow.tip.x < room.x || arrow.tip.x > room.x + room.width ||
           arrow.tip.y < room.y || arrow.tip.y > room.y + room.height;
}

void Combat::update(float dt, Player& player,bool locked) {
    bellFlash=std::max(0.f,bellFlash-dt);
    const auto existing=arrows.size();
    if (locked) triggerPassives(dt,player);
    slashLeft = std::max(0.0f, slashLeft - dt);
    for (auto& enemy : enemies) {
        tickCorrosion(*enemy,player.stats,dt);
        enemy->strikeLeft=std::max(0.f,enemy->strikeLeft-dt);
        enemy->flash = std::max(0.0f, enemy->flash - dt);
    }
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
        if (advanceArrow(*it,it->speed*step,*this,player.stats) || (it->target && it->lifetime<=1e-6))
            it=arrows.erase(it);
        else ++it;
    }

    // Hostile shots only collide with the player, never with enemies.
    for (auto it = shots.begin(); it != shots.end();) {
        it->center = Vector2Add(it->center, Vector2Scale(it->direction, it->speed * dt));
        Vector2 p = it->center;
        if (Vector2Distance(p, player.position()) <= radius + shotRadius) {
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
}
