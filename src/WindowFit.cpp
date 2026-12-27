#include "WindowFit.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

bool fitToMonitor(void* handle, WindowBounds fallback, double aspect) {
    HWND window = static_cast<HWND>(handle);
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    HMONITOR monitor = MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST);
    bool haveWorkArea = monitor && GetMonitorInfoW(monitor, &info);
    WindowBounds area = fallback;
    if (haveWorkArea) {
        const RECT& r = info.rcWork;
        area = {int(r.left), int(r.top), int(r.right - r.left), int(r.bottom - r.top)};
    }

    // Measure the real title bar and frame at this window's DPI, without scaling twice.
    RECT outer{}, client{};
    if (!GetWindowRect(window, &outer) || !GetClientRect(window, &client)) return false;
    int borderWidth = outer.right - outer.left - client.right;
    int borderHeight = outer.bottom - outer.top - client.bottom;
    if (area.width <= borderWidth || area.height <= borderHeight) return false;
    auto bounds = fitWindow(area, borderWidth, borderHeight, aspect, haveWorkArea);
    return SetWindowPos(window, nullptr, bounds.x, bounds.y, bounds.width, bounds.height,
                        SWP_NOZORDER | SWP_NOACTIVATE) != 0;
}
