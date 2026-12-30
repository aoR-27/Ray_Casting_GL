#pragma once

#include "voxel_grid.h"
#include <vector>
#include <cstdint>
#include <algorithm>

// ==========================================================================
// 阶段 1：八叉树节点数据结构
// ==========================================================================
// 54 = 3³×2 个 uint8 子节点指针，如果子节点为空则值为 0xFF
// 每层递归检查是否有连续的空区域跳过
// 核心数据结构：
//   - 1 个根节点，覆盖整个 N³ 体素空间
//   - 每个节点对应一个 2^k 大小的立方体区域
//   - 如果区域内全空或无子节点，则为叶节点
//   - 内部节点有 8 个子节点

// 节点用 16 字节对齐（4 × uint32）
#pragma pack(push, 4)
struct OctreeNode {
    int32_t  child_base;   // 子节点起始索引（叶节点为 -1）
    uint32_t child_mask;   // 低 8 位，1=子节点存在
    uint32_t color;        // 叶节点颜色 RGBA8 打包
    uint32_t normal;       // 叶节点法线，3×s8 打包
};
#pragma pack(pop)

// ==========================================================================
// 阶段 2：八叉树构建器 —— 将体素空间递归分割
// ==========================================================================

class Octree {
public:
    void Build(const VoxelGrid& grid) {
        m_nodes.clear();
        m_grid = &grid;
        m_N = grid.Size();
        m_root = BuildNode(0, 0, 0, m_N);
        if (m_root < 0) {
            // 完全空场景：创建一个空根节点
            m_root = 0;
            m_nodes.push_back({-1, 0, 0, 0});
        }
        m_grid = nullptr;
    }

    int RootIndex() const { return m_root; }
    int NodeCount() const { return (int)m_nodes.size(); }
    const std::vector<OctreeNode>& Nodes() const { return m_nodes; }

private:
    const VoxelGrid* m_grid = nullptr;
    int m_N = 0;
    int m_root = 0;
    std::vector<OctreeNode> m_nodes;

    // 递归构建八叉树
    // 返回: 节点在 m_nodes 中的索引，-1 表示全空
    int BuildNode(int x, int y, int z, int size) {
        // 先检查这个区域内是否有任何实体体素
        if (IsRegionEmpty(x, y, z, size))
            return -1;

        // 如果是 1×1×1 叶节点
        if (size == 1) {
            int idx = (int)m_nodes.size();
            const auto& colors = m_grid->Colors();
            const vec3& c = colors[z * m_N * m_N + y * m_N + x];
            OctreeNode node;
            node.child_base = -1;
            node.child_mask = 0xFF;  // 标记为实体叶节点
            node.color = PackColor(c);
            node.normal = PackNormal(ComputeNormal(x, y, z));
            m_nodes.push_back(node);
            return idx;
        }

        // 递归构建 8 个子节点
        int half = size / 2;
        int child_indices[8];
        uint32_t mask = 0;

        for (int i = 0; i < 8; i++) {
            int cx = x + (i & 1) * half;
            int cy = y + ((i >> 1) & 1) * half;
            int cz = z + ((i >> 2) & 1) * half;
            child_indices[i] = BuildNode(cx, cy, cz, half);
            if (child_indices[i] >= 0)
                mask |= (1u << i);
        }

        // 全空则返回 -1
        if (mask == 0)
            return -1;

        // 创建内部节点
        int idx = (int)m_nodes.size();
        m_nodes.push_back({-1, 0, 0, 0});  // 占位符

        // 分配 8 个连续的子节点槽
        int child_base = (int)m_nodes.size();
        m_nodes[idx].child_base = child_base;
        m_nodes[idx].child_mask = mask;

        // 填入子节点，空的用占位符
        for (int i = 0; i < 8; i++) {
            if (child_indices[i] >= 0)
                m_nodes.push_back(m_nodes[child_indices[i]]);
            else
                m_nodes.push_back({-1, 0, 0, 0});  // 空子节点
        }

        return idx;
    }

    // 检查区域是否完全空白
    bool IsRegionEmpty(int x, int y, int z, int size) const {
        const auto& empty = m_grid->EmptyFlags();
        for (int dz = 0; dz < size; dz++)
            for (int dy = 0; dy < size; dy++)
                for (int dx = 0; dx < size; dx++)
                    if (!empty[(z + dz) * m_N * m_N + (y + dy) * m_N + (x + dx)])
                        return false;
        return true;
    }

    // 计算体素梯度法线（中央差分）
    vec3 ComputeNormal(int x, int y, int z) const {
        const auto& empty = m_grid->EmptyFlags();

        auto occ = [&](int ox, int oy, int oz) -> float {
            if (ox < 0 || ox >= m_N || oy < 0 || oy >= m_N || oz < 0 || oz >= m_N)
                return 1.0f;  // 边界视为实体
            return empty[oz * m_N * m_N + oy * m_N + ox] ? 0.0f : 1.0f;
        };

        vec3 n;
        n.e[0] = occ(x + 1, y, z) - occ(x - 1, y, z);
        n.e[1] = occ(x, y + 1, z) - occ(x, y - 1, z);
        n.e[2] = occ(x, y, z + 1) - occ(x, y, z - 1);
        double len = std::sqrt(n.x() * n.x() + n.y() * n.y() + n.z() * n.z());
        if (len > 1e-10) {
            n.e[0] /= -len;  n.e[1] /= -len;  n.e[2] /= -len;
        } else {
            n = vec3(0, 1, 0);
        }
        return n;
    }

    static uint32_t PackColor(const vec3& c) {
        uint32_t r = (uint32_t)(std::clamp(c.x(), 0.0, 1.0) * 255.0) & 0xFF;
        uint32_t g = (uint32_t)(std::clamp(c.y(), 0.0, 1.0) * 255.0) & 0xFF;
        uint32_t b = (uint32_t)(std::clamp(c.z(), 0.0, 1.0) * 255.0) & 0xFF;
        return (r << 24) | (g << 16) | (b << 8) | 0xFF;
    }

    static uint32_t PackNormal(const vec3& n) {
        int nx = ((int)(std::clamp(n.x(), -1.0, 1.0) * 127.0) + 128) & 0xFF;
        int ny = ((int)(std::clamp(n.y(), -1.0, 1.0) * 127.0) + 128) & 0xFF;
        int nz = ((int)(std::clamp(n.z(), -1.0, 1.0) * 127.0) + 128) & 0xFF;
        return (nx << 24) | (ny << 16) | (nz << 8) | 0u;
    }
};
