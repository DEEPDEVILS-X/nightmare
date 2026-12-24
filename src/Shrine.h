#pragma once

namespace Art::Shrine {
void load();
void unload();
void backdrop(int floor);
void doorway(float openness, int look, float time);
void exitGate();
}
