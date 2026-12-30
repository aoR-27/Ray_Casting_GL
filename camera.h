#pragma once

#include "vec3.h"
#include <cmath>

// ==========================================================================
// 轨道相机控制
// ==========================================================================

struct OrbitCamera {
    float azimuth   = 0.6f;
    float elevation = 0.35f;
    float distance  = 48.0f;
    vec3  target    = {0, -45, 0};

    void GetFrame(vec3& pos, vec3& fwd, vec3& right, vec3& up) const {
        float a = azimuth, e = elevation, d = distance;
        pos = target + vec3(d * std::cos(e) * std::sin(a),
                            d * std::sin(e),
                            d * std::cos(e) * std::cos(a));
        vec3 dir = target - pos;
        double len = std::sqrt(dir.x()*dir.x() + dir.y()*dir.y() + dir.z()*dir.z());
        if (len > 1e-10) dir = dir * (1.0/len);
        fwd = vec3(dir.x(), dir.y(), dir.z());
        double rl = std::sqrt(fwd.x()*fwd.x() + fwd.z()*fwd.z());
        if (rl > 1e-6) {
            right = vec3(fwd.z()/rl, 0, -fwd.x()/rl);
            up    = vec3(-fwd.x()*fwd.y()/rl, rl, -fwd.z()*fwd.y()/rl);
        } else {
            right = vec3(1,0,0);
            up    = vec3(0,0, fwd.y() > 0 ? -1 : 1);
        }
    }
};

struct AppState {
    OrbitCamera camera;
    bool dragging = false;
    double lastMX = 0, lastMY = 0;
};
