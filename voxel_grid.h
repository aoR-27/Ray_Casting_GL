#pragma once

#include "vec3.h"
#include <vector>
#include <cmath>
#include <algorithm>

// ==========================================================================
// 体素网格 + 场景生成
// ==========================================================================

class VoxelGrid {
public:
    VoxelGrid(int size)
        : m_size(size), m_colors(size * size * size), m_empty(size * size * size, true) {}

    void SetVoxel(int x, int y, int z, const vec3& color) {
        if (x < 0 || x >= m_size || y < 0 || y >= m_size || z < 0 || z >= m_size) return;
        int idx = z * m_size * m_size + y * m_size + x;
        m_colors[idx] = color; m_empty[idx] = false;
    }

    void ClearVoxel(int x, int y, int z) {
        if (x < 0 || x >= m_size || y < 0 || y >= m_size || z < 0 || z >= m_size) return;
        int idx = z * m_size * m_size + y * m_size + x;
        m_colors[idx] = vec3(0,0,0); m_empty[idx] = true;
    }

    int Size() const { return m_size; }
    const std::vector<vec3>& Colors() const { return m_colors; }
    const std::vector<bool>& EmptyFlags() const { return m_empty; }

private:
    int m_size;
    std::vector<vec3>  m_colors;
    std::vector<bool>  m_empty;
};

// ---- 体素化辅助函数 ----

inline void Sphere(VoxelGrid& g, const vec3& c, double r, const vec3& col) {
    int rad = (int)std::ceil(r) + 1;
    int cx = (int)std::round(c.x()), cy = (int)std::round(c.y()), cz = (int)std::round(c.z());
    double r2 = r*r;
    for (int dz = -rad; dz <= rad; dz++)
        for (int dy = -rad; dy <= rad; dy++)
            for (int dx = -rad; dx <= rad; dx++)
                if (dx*dx + dy*dy + dz*dz <= r2) g.SetVoxel(cx+dx, cy+dy, cz+dz, col);
}

inline void Box(VoxelGrid& g, const vec3& c, int w, int h, int d, const vec3& col) {
    int cx = (int)std::round(c.x()), cy = (int)std::round(c.y()), cz = (int)std::round(c.z());
    for (int dz = -d/2; dz <= d/2; dz++)
        for (int dy = -h/2; dy <= h/2; dy++)
            for (int dx = -w/2; dx <= w/2; dx++)
                g.SetVoxel(cx+dx, cy+dy, cz+dz, col);
}

inline void CircleXZ(VoxelGrid& g, int cx, int cy, int cz, int r, const vec3& col) {
    int r2 = r*r;
    for (int dz = -r; dz <= r; dz++)
        for (int dx = -r; dx <= r; dx++)
            if (dx*dx + dz*dz <= r2) g.SetVoxel(cx+dx, cy, cz+dz, col);
}

inline void RingXZ(VoxelGrid& g, int cx, int ys, int ye, int cz, int r, int t, const vec3& col) {
    for (int dy = ys; dy <= ye; dy++)
        for (int dz = -r; dz <= r; dz++)
            for (int dx = -r; dx <= r; dx++)
                if (std::fabs(std::sqrt(double(dx*dx+dz*dz)) - r) <= t)
                    g.SetVoxel(cx+dx, dy, cz+dz, col);
}

// ---- 生成幻想风格的神庙场景 ----
inline VoxelGrid GenerateScene(int N) {
    VoxelGrid g(N);
    float s = N / 128.0f;          // 几何体缩放因子
    int cx = N / 2, cz = N / 2;
    int yBase = (N - 128) / 2;     // y 偏移，使场景居中

    int tile = std::max(1, int(8 * s));
    for (int y = yBase; y < yBase + 2; y++)
        for (int z = 0; z < N; z++)
            for (int x = 0; x < N; x++)
                g.SetVoxel(x, y, z, ((x/tile)+(z/tile))%2
                    ? vec3(0.25,0.25,0.28) : vec3(0.12,0.12,0.14));

    CircleXZ(g, cx, yBase + int(2*s), cz, int(28*s), vec3(0.45,0.40,0.35));
    CircleXZ(g, cx, yBase + int(3*s), cz, int(27*s), vec3(0.50,0.44,0.38));

    Box(g, vec3(cx, yBase + int(4*s),  cz), int(36*s), int(3*s), int(36*s), vec3(0.65,0.50,0.35));
    Box(g, vec3(cx, yBase + int(7*s),  cz), int(28*s), int(3*s), int(28*s), vec3(0.70,0.45,0.30));
    Box(g, vec3(cx, yBase + int(10*s), cz), int(20*s), int(3*s), int(20*s), vec3(0.75,0.40,0.25));
    Box(g, vec3(cx, yBase + int(13*s), cz), int(12*s), int(3*s), int(12*s), vec3(0.80,0.35,0.20));
    Box(g, vec3(cx, yBase + int(16*s), cz), int(8*s),  int(5*s), int(8*s),  vec3(0.85,0.75,0.50));

    for (int dy = int(2*s); dy <= int(5*s); dy += int(s)) {
        int h = (dy <= int(3*s)) ? int(4*s) : (dy <= int(4*s)) ? int(2*s) : int(1*s);
        for (int dx = -h; dx <= h; dx++)
            for (int dz = int(17*s); dz <= int(19*s); dz++)
                g.ClearVoxel(cx+dx, yBase+dy, cz+dz);
    }

    RingXZ(g, cx, yBase+int(4*s), yBase+int(6*s), cz, int(20*s), std::max(1,int(1*s)), vec3(0.60,0.55,0.40));
    RingXZ(g, cx, yBase+int(7*s), yBase+int(9*s), cz, int(16*s), std::max(1,int(1*s)), vec3(0.60,0.55,0.40));
    RingXZ(g, cx, yBase+int(10*s),yBase+int(12*s),cz, int(12*s), std::max(1,int(1*s)), vec3(0.60,0.55,0.40));

    auto pillar = [&](int x, int z, const vec3& cry) {
        Box(g, vec3(x, yBase+int(2*s), z), int(3*s), int(14*s), int(3*s), vec3(0.50,0.45,0.40));
        Sphere(g, vec3(x, yBase+int(19*s), z), 4.0*s, cry);
    };
    pillar(cx-int(16*s), cz+int(15*s), vec3(0.2,0.6,0.9));
    pillar(cx+int(16*s), cz+int(15*s), vec3(0.2,0.6,0.9));
    pillar(cx-int(16*s), cz-int(15*s), vec3(0.9,0.2,0.3));
    pillar(cx+int(16*s), cz-int(15*s), vec3(0.9,0.7,0.1));

    Sphere(g, vec3(cx, yBase+int(24*s), cz), 5.0*s, vec3(1.0,0.9,0.6));

    for (int s2 = 0; s2 < 4; s2++) {
        int pz = cz+int(22*s)+s2*int(4*s);
        Box(g, vec3(cx-int(10*s), yBase+int(2*s), pz), int(2*s),int(4*s),int(2*s), vec3(0.55,0.50,0.40));
        Box(g, vec3(cx+int(10*s), yBase+int(2*s), pz), int(2*s),int(4*s),int(2*s), vec3(0.55,0.50,0.40));
        Sphere(g, vec3(cx-int(10*s), yBase+int(7*s), pz), 1.5*s, vec3(1.0,0.6,0.1));
        Sphere(g, vec3(cx+int(10*s), yBase+int(7*s), pz), 1.5*s, vec3(1.0,0.6,0.1));
    }

    Sphere(g, vec3(cx-int(20*s), yBase+int(32*s), cz-int(15*s)), 3.0*s, vec3(0.3,0.8,0.7));
    Sphere(g, vec3(cx+int(22*s), yBase+int(30*s), cz+int(18*s)), 2.5*s, vec3(0.8,0.3,0.7));
    Sphere(g, vec3(cx-int(10*s), yBase+int(37*s), cz+int(10*s)), 2.0*s, vec3(0.7,0.8,0.3));

    return g;
}
