#pragma once
#include "Layout.h"
#include <algorithm>
#include <optional>

// Client coordinates and mouse positions are both in raylib window units.
struct Viewport {
    float scale = 0;
    Rectangle content{};

    Viewport(int clientWidth, int clientHeight) {
        if (clientWidth <= 0 || clientHeight <= 0) return;
        scale = std::min(float(clientWidth) / Balance::width, float(clientHeight) / Balance::height);
        float w = Balance::width * scale;
        float h = Balance::height * scale;
        content = {(clientWidth - w) / 2, (clientHeight - h) / 2, w, h};
    }

    Vector2 toWindow(Vector2 point) const {
        return {content.x + point.x * scale, content.y + point.y * scale};
    }

    std::optional<Vector2> toWorld(Vector2 mouse) const {
        auto canvas = toCanvas(mouse);
        if (!canvas) return std::nullopt;
        const auto& camera = Layout::camera;
        return Vector2{camera.target.x + (canvas->x - camera.offset.x) / camera.zoom,
                       camera.target.y + (canvas->y - camera.offset.y) / camera.zoom};
    }

    std::optional<Vector2> toCanvas(Vector2 mouse) const {
        if (scale == 0 || mouse.x < content.x || mouse.x >= content.x + content.width ||
            mouse.y < content.y || mouse.y >= content.y + content.height) return std::nullopt;
        return Vector2{(mouse.x - content.x) / scale, (mouse.y - content.y) / scale};
    }
};
