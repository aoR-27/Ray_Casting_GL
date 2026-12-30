#pragma once

#include "opengl_loader.h"
#include "octree.h"
#include <vector>

// ==========================================================================
// OpenGL 工具：八叉树 Buffer Texture + 全屏四边形
// ==========================================================================

static GLuint CreateOctreeBuffer(const Octree& octree) {
    const auto& nodes = octree.Nodes();
    if (nodes.empty()) return 0;

    GLuint buf, tex;
    glGenBuffers(1, &buf);
    glBindBuffer(GL_TEXTURE_BUFFER, buf);
    glBufferData(GL_TEXTURE_BUFFER,
                 nodes.size() * sizeof(OctreeNode),
                 nodes.data(), GL_STATIC_DRAW);

    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_BUFFER, tex);
    glTexBuffer(GL_TEXTURE_BUFFER, GL_RGBA32UI, buf);

    // 解除绑定，保持纹理绑定以便后续使用
    glBindBuffer(GL_TEXTURE_BUFFER, 0);
    return tex;
}

static GLuint CreateFullscreenQuad() {
    float verts[] = { -1,-1, 1,-1, -1,1, 1,1 };
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    return vao;
}
