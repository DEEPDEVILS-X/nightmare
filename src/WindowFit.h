#pragma once
#include <algorithm>

struct WindowBounds {
    int x, y, width, height;
};

// The target fraction applies to the client area. The outer frame must fit too.
inline WindowBounds fitWindow(WindowBounds area, int borderWidth, int borderHeight,
                              double aspect, bool workArea) {
    const double fraction = workArea ? 0.92 : 0.85;
    double w = std::min(area.width * fraction, double(area.width - borderWidth));
    double h = std::min(area.height * fraction, double(area.height - borderHeight));
    int outerWidth = int(std::min(w, h * aspect)) + borderWidth;
    int outerHeight = int(std::min(h, w / aspect)) + borderHeight;
    return {area.x + (area.width - outerWidth) / 2, area.y + (area.height - outerHeight) / 2,
            outerWidth, outerHeight};
}

bool fitToMonitor(void* handle, WindowBounds fallback, double aspect);
