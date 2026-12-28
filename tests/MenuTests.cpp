#include "Menu.h"
#include "Language.h"
#include "Viewport.h"
#include <iostream>
#include <string>
#include <stdexcept>

// Check codepoint coverage without creating a window or rendering text.
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "../third_party/raylib/src/external/stb_truetype.h"

int main() {
    using A=MenuAction;
    int checks=0;
    auto check=[&](bool ok) {
        if (!ok) throw std::runtime_error("Menu check failed: "+std::to_string(checks+1));
        ++checks;
    };
    auto bytes=Language::systemFont();
    stbtt_fontinfo font{};
    check(!bytes.empty() && stbtt_InitFont(&font,bytes.data(),0));
    auto codes=Language::characters();
    check(codes.size()>150);
    for (int code : codes) check(stbtt_FindGlyphIndex(&font,code)!=0);
    // Check actual font advances at HUD sizes without rasterizing any glyphs.
    const float scale=stbtt_ScaleForPixelHeight(&font,float(Language::atlasSize));
    auto fits=[&](const char* text,int size,int limit) {
        float width=0;
        for (auto p=text;*p;) {
            int length=0,advance=0;
            int code=GetCodepointNext(p,&length);
            stbtt_GetCodepointHMetrics(&font,code,&advance,nullptr);
            if (p!=text) width+=Language::spacing;
            width+=int(advance*scale)*float(Language::chineseSize(size))/Language::atlasSize;
            p+=length;
        }
        if (width>limit) std::cerr << text << " width=" << width << " limit=" << limit << std::endl;
        check(width<=limit);
    };
    check(Language::chineseSize(14)>=20);
    fits(TextFormat(Language::tr("HP %d / %d"),100,100),16,116);
    fits(TextFormat(Language::tr("[R] POTIONS  %d/%d"),1,3),17,180);
    fits(TextFormat(Language::tr("LV %d"),99),17,68);
    fits(TextFormat(Language::tr("XP %d/%d"),999,999),15,116);
    fits(Language::tr("DEFEAT FOES FOR XP"),14,180);
    fits(Language::tr("Quit without saving progress?"),28,550);
    fits(Language::tr("LANGUAGE   < English >"),23,330);
    fits(Language::tr("SWORD"),18,78);
    check(Language::chinese());
    check(std::string(Language::tr("Quit without saving progress?"))=="退出后不保存进度，确认退出？");
    check(std::string(Language::tr("YES"))=="是的" && std::string(Language::tr("NO"))=="不是");

    const char* shortcuts="F4 / F6 / F8   ELITES       F5 / F10   BOSSES";
#ifdef NDEBUG
    check(std::string(Language::tr(shortcuts))==shortcuts);
#else
    check(std::string(Language::tr(shortcuts))!=shortcuts);
#endif
    Room game(7);
    Menu menu;
    auto act=[&](A a) { menu.act(game,a); };
    act(A::Move);
    act(A::Accept);
    check(menu.settings && game.screen==Screen::Title);
    act(A::Language);
    check(!Language::chinese() && std::string(Language::tr("YES"))=="YES");
    act(A::Accept);
    check(Language::chinese());
    act(A::Back);
    check(!menu.settings && menu.selected==0);
    act(A::Settings);
    act(A::Move);
    act(A::Accept);
    check(!menu.settings);
    act(A::Accept);
    check(game.screen==Screen::Battle);
    check(game.floorNumber==1 && game.currentRoom().id==0 &&
          game.currentRoom().kind==Dungeon::Kind::Entrance && game.visitedCount()==1);
    check(!game.locked() && !game.liveBoss() && game.combat.enemies.empty() &&
          game.player.health()==100 && game.kills==0 && game.experience.level==1);
    check(game.currentRoom().nextOnMainPath==1 && game.currentFloor().rooms.at(1).kind==Dungeon::Kind::Battle);
    game.kills=3;
    game.player.upgrade(Upgrade::Scythe);
    game.pauseOrResume();
    act(A::Title);
    check(menu.confirming && menu.selected==1);
    act(A::Accept);
    check(!menu.confirming && game.screen==Screen::Paused);
    act(A::Title);
    act(A::Move);
    act(A::Back);
    check(!menu.confirming && game.screen==Screen::Paused && game.kills==3);
    act(A::Back);
    check(game.screen==Screen::Battle && game.player.attributes().meleeId==WeaponId::Scythe);
    game.pauseOrResume();
    act(A::Move);
    act(A::Accept);
    check(menu.confirming);
    act(A::Move);
    act(A::Accept);
    check(!game.exploring() && game.screen==Screen::Title && !menu.confirming);
    act(A::Accept);
    check(game.kills==0 && game.player.attributes().meleeId==WeaponId::Rapier);
    for (auto screen : {Screen::Title,Screen::Paused}) {
        Viewport view(900,700);
        auto first=menu.button(0,screen);
        auto second=menu.button(1,screen);
        auto hit=view.toCanvas(view.toWindow({second.x+10,second.y+10}));
        check(hit && CheckCollisionPointRec(*hit,second) && !CheckCollisionPointRec(*hit,first));
    }
    std::cout << "menu checks=" << checks << " font codepoints=" << codes.size() << " failures=0\n";
}
