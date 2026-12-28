#pragma once
#include "Room.h"
#include "Shrine.h"
#include "raymath.h"
#include <cmath>

namespace Art {
constexpr Theme themes[Room::floorCount] = {
    Theme::Gate, Theme::Pool, Theme::Nerves, Theme::Ribs, Theme::Eye,
    Theme::Pool, Theme::Nerves, Theme::Ribs, Theme::Gate, Theme::Eye
};

enum class Event { None, Tears, Hand, Walls, Reflection };

// One themed event per floor. Room identity survives menus and revisits.
struct Visuals {
    Theme theme=Theme::Gate;
    bool hall=false;
    int floor=0;
    int roomId=Dungeon::noRoom;
    Event event=Event::None;
    int eventRoom=Dungeon::noRoom;
    float eventTime=0;
    bool leftFirst=false;
    static constexpr float finished=6.f;

    float poolTime() const {
        return event==Event::Hand && eventRoom==roomId ? eventTime : 0.f;
    }

    float tears() const {
        return event==Event::Tears && eventRoom==roomId ? eventTime : -1.f;
    }

    Event eligible(const Room& game) const {
        const auto& r=game.currentRoom();
        if (game.screen==Screen::Victory && hall && floor==Room::floorCount)
            return Event::Reflection;
        if (game.screen==Screen::Reward && r.kind==Dungeon::Kind::Shrine &&
            (theme==Theme::Nerves || theme==Theme::Ribs))
            return Event::Walls;
        if (game.screen!=Screen::Battle) return Event::None;
        if (theme==Theme::Gate && r.neighbor(Dungeon::Direction::North)!=Dungeon::noRoom)
            return Event::Tears;
        if (theme==Theme::Pool && r.kind==Dungeon::Kind::Battle && game.combat.slashLeft>0)
            return Event::Hand;
        return Event::None;
    }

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
    // Return true only on the frame that starts a new event.
    bool update(const Room& game, Screen previousScreen,int oldHp,Vector2 previous,float dt) {
        if (!game.exploring()) {
            if (floor!=0) *this=Visuals{};
            time+=dt;
            return false;
        }
        bool newRun=game.screen==Screen::Battle && (previousScreen==Screen::Title ||
            previousScreen==Screen::Defeat || previousScreen==Screen::Victory);
        if (newRun || floor!=game.floorNumber) {
            *this=Visuals{};
            floor=game.floorNumber;
            theme=themes[floor-1];
        }
        bool entered=roomId!=game.currentRoom().id;
        if (entered) {
            roomId=game.currentRoom().id;
            hall=game.currentRoom().kind==Dungeon::Kind::Boss;
            trail={};
            stride=hurt=0;
            if (event!=Event::None) eventTime=finished;
        }
        if (game.screen==Screen::Paused || game.screen==Screen::LevelUp ||
            game.screen==Screen::Chest) return false;

        bool started=false;
        if (event==Event::None) {
            event=eligible(game);
            if (event!=Event::None) {
                eventRoom=roomId;
                leftFirst=game.player.position().x>=Balance::playerSpawn.x;
                started=true;
            }
        }
        if (event==Event::Walls && game.screen!=Screen::Reward) eventTime=finished;
        if (event!=Event::None && game.screen!=Screen::Defeat)
            eventTime=std::min(finished,eventTime+dt);
        if (game.screen==Screen::Reward) return started;

        if (game.screen==Screen::Battle && !entered) updateTrail(game.player,previous,dt);
        else trail={};
        float distance=Vector2Distance(previous,game.player.position());
        if (!entered && game.screen==Screen::Battle && !game.player.rolling() &&
            distance>0 && distance<=game.player.attributes().speed*dt+.01f)
            stride=std::fmod(stride+distance,64.f);
        else stride=0;
        if (game.screen!=Screen::Victory) time+=dt;
        hurt=std::max(0.f,hurt-dt);
        if (!entered && game.screen==Screen::Battle && game.player.health()<oldHp) hurt=Balance::hitFlash;
        open=game.screen==Screen::Victory ? std::max(0.f,open-dt*2.5f) : 1.f;
        return started;
    }
};
}
