#pragma once
#include "raylib.h"
#include <vector>

struct Viewport;
namespace Language {
constexpr int atlasSize=48;
constexpr float spacing=0.5f;
constexpr int chineseSize(int size) {
    return size<16 ? size+6 : size<24 ? size+5 : size+4;
}
void drawWindowText(const Viewport& view);
bool chinese();
void toggle();
const char* tr(const char* english);
std::vector<int> characters();
std::vector<unsigned char> systemFont();
void load();
void unload();
void draw(const char* text,int x,int y,int size,Color color);
int measure(const char* text,int size);
}
