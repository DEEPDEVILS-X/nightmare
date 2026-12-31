#include "Language.h"
#include "Viewport.h"
#include <cmath>
#include <string>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <set>

namespace Language {
namespace {
bool useChinese=true;
bool available=true;
Font font{};
// TextFormat reuses temporary buffers, so keep our own copy until presentation.
struct Label {
    std::string text;
    Vector2 position;
    float size;
    Color color;
};
std::vector<Label> labels;
struct Entry { const char* en; const char* zh; };
constexpr Entry words[] = {
    {"SWORD", "猎人细剑"},
    {"BOW", "骨弓"},
    {"SCYTHE", "缝肉镰"},
    {"CROSSBOW", "脊针弩"},
    {"HEAVY", "裂颌重刃"},
    {"EYES", "千瞳弓"},
    {"ROLL", "翻滚"},
    {"%.2f s", "%.2f 秒"},
    {"READY", "就绪"},
    {"W03  SCYTHE", "W03  缝肉镰"},
    {"W04  CROSSBOW", "W04  脊针弩"},
    {"POTION  +1    [R] HEAL %d", "凝血药瓶 +1    [R] 恢复 %d 生命"},
    {"WHETSTONE  +%d DMG", "猩红磨刀石  伤害 +%d"},
    {"FRENZY  +%d DMG / %d FIGHTS", "狂热腺体  伤害 +%d，持续 %d 场战斗"},
    {"WARM HEART  +%d HP", "温热心瓣  恢复 %d 生命"},
    {"CRYSTAL  +%d HP AND MAX HP", "余血结晶  生命与上限 +%d"},
    {"MELEE DAMAGE  +%d", "近战伤害 +%d"},
    {"DAMAGE PER ARROW  +%d", "每箭伤害 +%d"},
    {"HP AND MAX HP  +%d", "生命与上限 +%d"},
    {"BOTH WEAPONS  +%d DMG", "全武器伤害 +%d"},
    {"MOVE SPEED  +%.0f", "移动速度 +%.0f"},
    {"MELEE RANGE  +%.0f", "近战半径 +%.0f"},
    {"RANGED  +1 ARROW", "远程箭数 +1"},
    {"Potions %d", "药瓶 %d"},
    {"%s   Extra arrows 55%%", "%s   附加箭伤害 55%%"},
    {"%s   Per fight", "%s   每场战斗刷新"},
    {"U01 Blood Edge", "U01 血刃"},
    {"U02 Giant Heart", "U02 巨人心室"},
    {"U03 Light Bones", "U03 轻骨"},
    {"U04 Long Arms", "U04 延肢"},
    {"U04 Long Arms   Melee range +%.0f/level", "U04 延肢   所有近战攻击半径 +%.0f/层"},
    {"%s radius: %.0f -> %.0f px", "%s攻击半径 %.0f -> %.0f 像素"},
    {"U05 Compound Eye", "U05 复眼"},
    {"U06 Molt", "U06 蜕皮"},
    {"U07 Zeal", "U07 狂信"},
    {"U08 Leech", "U08 吮血"},
    {"U09 Soul Hunt", "U09 猎魂"},
    {"U10 Death Knell", "U10 丧钟"},
    {"U11 Mirror Skin", "U11 镜皮"},
    {"%d arrows x %d", "追踪箭 %d 枚 x %d"},
    {"Reflect %d%%", "反伤 %d%%"},
    {"%s   Every 5s", "%s   每 5 秒触发"},
    {"%s   +1 block / 5s", "%s   每 5 秒蓄一次格挡"},
    {"SOUL", "猎魂"},
    {"BELL", "丧钟"},
    {"MIRROR", "镜皮"},
    {"U12 Fangs", "U12 利齿"},
    {"U13 Rend", "U13 开膛"},
    {"U14 Last Stand", "U14 濒死狂热"},
    {"U15 Corrosion", "U15 腐蚀"},
    {"U16 Alchemist", "U16 药剂师"},
    {"U17 Blood Burst", "U17 血爆"},
    {"%s   On kill, no chains", "%s   击杀触发，不连锁"},
    {"LAST STAND +%d%%", "濒死狂热 伤害 +%d%%"},
    {"Leech %d%%", "直伤吸血 %d%%"},
    {"Crit %d%%", "暴击率 %d%%"},
    {"+%d%% / tier", "每阶暴击 +%d%%"},
    {"DMG +%d%%", "伤害 +%d%%"},
    {"%d per tick", "每跳 %d 点"},
    {"Heal %d", "每瓶回复 %d"},
    {"%d DMG / %d px", "%d 伤害 / %d 半径"},
    {"%s   HP <= 50%%", "%s   生命不高于一半"},
    {"%s   Every 0.5s for 2s", "%s   每 0.5 秒，持续 2 秒"},
    {"%s   +%d potion(s)", "%s   立即获得 %d 瓶药"},
    {"[R] %d POTIONS  +%d", "[R] 药瓶 %d  回复 %d"},
    {"U19 Frozen Time", "U19 凝固时间"},
    {"U20 Shell Seal", "U20 甲壳圣印"},
    {"Attack +%.0f%%", "攻速 +%.0f%%"},
    {"Shields %d", "护盾 %d 层"},
    {"INVERTED SHRINE  +2", "逆泪祭坛  任选一项 +2 层"},
    {"HP %d / %d", "生命 %d/%d"},
    {"Melee %d    Arrow %d", "近战 %d  主箭 %d"},
    {"%.0f px/s", "%.0f 像素/秒"},
    {"%.0f px", "%.0f 像素"},
    {"%d arrows per shot", "每次射出 %d 箭"},
    {"%.2f s per roll", "翻滚冷却 %.2f 秒"},
    {"%s %d   RANGE %.0f   %s %s", "%s %d   半径 %.0f   %s %s"},
    {"SPEED %.0f      ROLL %.2f s", "移速 %.0f      翻滚冷却 %.2f 秒"},
    {"%s   %.2fs   SPD %.0f", "伤害 %s   %.2f 秒   箭速 %.0f"},
    {"%d DMG   %.2fs   R %.0f   %.0f deg", "伤害 %d   %.2f 秒   半径 %.0f   %.0f 度"},
    {"LEVEL UP    %d LEFT", "升级    剩余 %d 次"},
    {"SHRINE BLESSING", "祭坛赐福"},
    {"CHEST    PICK ONE", "宝箱    选择一项"},
    {"UNAVAILABLE", "不可领取"},
    {"NOW", "当前"},
    {"NEW", "入袋并装备"},
#ifndef NDEBUG
    {"F4 / F6 / F8   ELITES       F5 / F10   BOSSES", "F4 / F6 / F8   精英挑战       F5 / F10   首领战"},
#endif
    {"JAW HOUND", "裂颌祭犬"},
    {"INVERTED EYE", "逆泪浮眼"},
    {"STITCHED EXECUTIONER", "缝眼执刑者"},
    {"JAW CHEST", "颚骨宝箱    选择一项"},
    {"INVERTED SHRINE", "倒悬祭坛    选择一项"},
    {"SEALED CHEST", "封印宝箱    选择一项"},
    {"W05  JAWBLADE", "W05  裂颌重刃"},
    {"W06  THOUSAND EYES", "W06  千瞳弓"},
    {"B07  BLOOD PACT", "B07  嗜血契约"},
    {"B10  FINAL OFFERING", "B10  终末献祭"},
    {"Heal %d HP after each fight", "此后每清一间战斗房回复 %d 生命"},
    {"Roll %.2f s, same distance", "翻滚无敌延长至 %.2f 秒，位移不变"},
    {"Both +%d DMG   Max HP -%d (%d)", "双武器伤害 +%d   生命上限 -%d（降至 %d）"},
    {"DOORS LOCKED    -    DEFEAT ALL ENEMIES", "房门已锁    击败所有敌人"},
    {"NORTH", "北"},
    {"EAST", "东"},
    {"SOUTH", "南"},
    {"WEST", "西"},
    {"[E]  FINAL BATTLE    -    NO RETURN", "[E]  进入最终决战    无法返回"},
    {"[E]  CHALLENGE ELITE", "[E]  挑战精英"},
    {"[E]  GO %s    -    ROOM %d", "[E]  向%s走    房间 %d"},
    {"MOVE TO THE STAIRS IN THE CENTER", "走到房间中央的楼梯处"},
    {"REWARDS AND ELITE REMAIN    [E] AGAIN TO DESCEND    ESC CANCEL", "还有未领奖励和精英敌人    再按 [E] 进入下一层    Esc 取消"},
    {"UNCLAIMED REWARDS    [E] AGAIN TO DESCEND    ESC CANCEL", "还有未领取的奖励    再按 [E] 进入下一层    Esc 取消"},
    {"[E]  DESCEND TO FLOOR %d", "[E]  前往第 %d 层"},
    {"SHRINE EXHAUSTED", "祭坛已使用"},
    {"[E]  CHOOSE A BLESSING", "[E]  选择赐福"},
    {"EMPTY CHEST", "宝箱已空"},
    {"[E]  OPEN CHEST", "[E]  打开宝箱"},
    {"APPROACH A DOOR AND PRESS [E]    -    GOLD MARKS THE MAIN PATH", "靠近房门按 [E]    金色标记指引主路"},
    {"FLOOR  %d / %d", "楼层  %d / %d"},
    {"[R] POTIONS  %d", "[R] 凝血药瓶  %d"},
    {"WHETSTONE  %d", "猩红磨刀石  %d"},
    {"FRENZY  %d FIGHTS", "狂热腺体  %d 场战斗"},
    {"LV %d", "等级 %d"},
    {"XP %d/%d", "经验 %d/%d"},
    {"[L]  UPGRADE x%d", "[L]  升级 x%d"},
    {"DEFEAT FOES FOR XP", "击败敌人获取经验"},
    {"ROOM %d", "房间 %d"},
    {"VISITED %d/%d", "已探索 %d/%d"},
    {"KILLS %d", "击杀 %d"},
    {"OBJECTIVE", "当前目标"},
    {"DESCEND", "进入下一层"},
    {"EXPLORE", "探索房间"},
    {"SLAY THE WATCHER", "击败守望者"},
    {"CLEAR THE ROOM", "消灭所有敌人"},
    {"PICK AN UPGRADE", "选择奖励"},
    {"VICTORY", "胜利"},
    {"DEFEAT", "失败"},
    {"WATCHER  %d/%d", "守望者  %d/%d"},
    {"RMB  ROLL   ESC  PAUSE", "右键 翻滚   Esc 暂停"},
    {"%s    ESC  CLOSE", "%s    Esc 关闭"},
    {"PAUSED", "游戏暂停"},
    {"MELEE", "近战"},
    {"RANGED", "远程"},
    {"[C] NEXT", "[C] 下一把"},
    {"[Q] MELEE", "[Q] 近战记忆"},
    {"[Q] RANGED", "[Q] 远程记忆"},
    {"PASSIVES", "被动效果"},
    {"UP / DOWN  PAGE %zu/%zu     LEFT / RIGHT  SELECT", "上下翻页 %zu/%zu     左右选择菜单"},
    {"FRENZY  %d LEFT", "狂热剩余 %d 场"},
    {"FLOOR  %d / %d      KILLS  %d", "楼层  %d / %d      击杀  %d"},
    {"ENTER  RESTART      T  TITLE", "Enter 重新开始      T 回到主菜单"},
    {"START GAME   [ENTER]", "开始游戏   [Enter]"},
    {"SETTINGS   [S]", "设置   [S]"},
    {"SETTINGS", "设置"},
    {"LANGUAGE   < English >", "语言   < 简体中文 >"},
    {"BACK   [ESC]", "返回   [Esc]"},
    {"RESUME   [ESC]", "继续游戏   [Esc]"},
    {"MAIN MENU   [T]", "回到主菜单   [T]"},
    {"Quit without saving progress?", "退出后不保存进度，确认退出？"},
    {"YES", "是的"},
    {"NO", "不是"},
    {"UP / DOWN    ENTER TO SELECT", "上下键选择    回车确认"},
};
}

bool chinese() { return useChinese; }
void toggle() { if (available) useChinese=!useChinese; }

const char* tr(const char* english) {
    if (useChinese)
        for (const auto& entry : words)
            if (std::strcmp(english,entry.en)==0) return entry.zh;
    return english;
}

std::vector<int> characters() {
    std::set<int> codes;
    for (int c=32;c<=126;++c) codes.insert(c);
    for (const auto& entry : words) {
        for (auto p=entry.zh; *p;) {
            int bytes=0;
            codes.insert(GetCodepointNext(p,&bytes));
            p+=bytes;
        }
    }
    return {codes.begin(),codes.end()};
}

std::vector<unsigned char> systemFont() {
    wchar_t root[1024]{};
    size_t count=0;
    if (_wgetenv_s(&count,root,1024,L"WINDIR") || !count) return {};
    for (auto file : {"msyhbd.ttc","msyh.ttc","simhei.ttf","simsun.ttc"}) {
        std::ifstream stream(std::filesystem::path(root)/"Fonts"/file,std::ios::binary|std::ios::ate);
        if (!stream || stream.tellg()<32) continue;
        std::vector<unsigned char> data(static_cast<size_t>(stream.tellg()));
        stream.seekg(0);
        if (!stream.read(reinterpret_cast<char*>(data.data()),data.size())) continue;
        // raylib expects a single TTF at offset zero. TTC table offsets are
        // absolute, so only the first face's directory needs moving in memory.
        if (std::memcmp(data.data(),"ttcf",4)==0) {
            size_t offset=0;
            for (int i=12;i<16;++i) offset=offset*256+data[i];
            if (offset+12>data.size()) continue;
            size_t tables=data[offset+4]*256+data[offset+5];
            size_t length=12+16*tables;
            if (offset+length>data.size()) continue;
            std::memmove(data.data(),data.data()+offset,length);
        }
        return data;
    }
    return {};
}

void load() {
    auto data=systemFont();
    auto codes=characters();
    if (!data.empty())
        font=LoadFontFromMemory(".ttf",data.data(),int(data.size()),atlasSize,codes.data(),int(codes.size()));
    if (!font.texture.id || font.texture.id==GetFontDefault().texture.id) {
        TraceLog(LOG_WARNING,"Chinese system font unavailable, using English");
        available=false;
        useChinese=false;
        font={};
        return;
    }
    GenTextureMipmaps(&font.texture);
    SetTextureFilter(font.texture,font.texture.mipmaps>1 ? TEXTURE_FILTER_TRILINEAR : TEXTURE_FILTER_BILINEAR);
}

void unload() {
    labels.clear();
    if (font.texture.id) UnloadFont(font);
    font={};
}

bool windowText(const char* text) {
    return useChinese && font.texture.id && std::strcmp(text,"NIGHTMARE")!=0;
}

void draw(const char* text,int x,int y,int size,Color color) {
    if (!windowText(text)) {
        DrawText(text,x,y,size,color);
        return;
    }
    float height=float(chineseSize(size));
    labels.push_back({text,{float(x),y+(size-height)/2},height,color});
}

int measure(const char* text,int size) {
    if (!windowText(text)) return MeasureText(text,size);
    return int(std::ceil(MeasureTextEx(font,text,float(chineseSize(size)),spacing).x));
}

// Keep pixel art on the nearest-filtered canvas, but sample glyphs only once.
void drawWindowText(const Viewport& view) {
    for (const auto& label : labels) {
        auto pos=view.toWindow(label.position);
        pos={std::round(pos.x),std::round(pos.y)};
        DrawTextEx(font,label.text.c_str(),pos,label.size*view.scale,spacing*view.scale,label.color);
    }
    labels.clear();
}
}
