#pragma once

#include "opengl_loader.h"

// ==========================================================================
// GLSL 着色器源码
// ==========================================================================

static const char* kVertSrc = R"glsl(
#version 330 core
layout(location = 0) in vec2 aPos;
out vec2 vUV;
void main() {
    vUV = aPos * 0.5 + 0.5;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)glsl";

static const char* kFragSrc = R"glsl(
#version 330 core

in vec2 vUV;
out vec4 FragColor;

uniform vec3  uCamPos;
uniform vec3  uCamRight;
uniform vec3  uCamUp;
uniform vec3  uCamFwd;
uniform float uFov;
uniform vec2  uResolution;

uniform usamplerBuffer uOctree;
uniform int             uRootNode;
uniform ivec3           uGridSize;
uniform vec3            uWorldMin;
uniform vec3            uWorldMax;

vec3 UnpackColor(uint c) {
    return vec3(
        float((c >> 24) & 0xFFu),
        float((c >> 16) & 0xFFu),
        float((c >> 8)  & 0xFFu)
    ) / 255.0;
}

vec3 UnpackNormal(uint p) {
    return normalize(vec3(
        (float((p >> 24) & 0xFFu) - 128.0) / 127.0,
        (float((p >> 16) & 0xFFu) - 128.0) / 127.0,
        (float((p >> 8)  & 0xFFu) - 128.0) / 127.0
    ));
}

bool HitAABB(vec3 ro, vec3 rd, vec3 bmin, vec3 bmax,
             out float tmin, out float tmax) {
    vec3 inv = 1.0 / rd;
    vec3 t0  = (bmin - ro) * inv;
    vec3 t1  = (bmax - ro) * inv;
    vec3 lo  = min(t0, t1);
    vec3 hi  = max(t0, t1);
    tmin = max(max(lo.x, lo.y), lo.z);
    tmax = min(min(hi.x, hi.y), hi.z);
    return tmax >= max(tmin, 0.0);
}

vec3 Sky(vec3 rd) {
    float t = 0.5 * (rd.y + 1.0);
    return mix(vec3(1.0), vec3(0.5, 0.7, 1.0), t);
}

void ReadNode(int idx, out int child_base, out uint child_mask,
              out vec3 color, out vec3 normal) {
    uvec4 d = texelFetch(uOctree, idx);
    child_base = int(d.x);
    child_mask = d.y;
    color      = UnpackColor(d.z);
    normal     = UnpackNormal(d.w);
}

bool OctreeQuery(vec3 q, out vec3 color, out vec3 normal) {
    int node = uRootNode;
    ivec3 origin = ivec3(0);
    int size = uGridSize.x;
    for (int d = 0; d < 10; d++) {
        int cb; uint cm; vec3 col, nrm;
        ReadNode(node, cb, cm, col, nrm);
        if (cb == -1) {
            if (cm != 0u) { color = col; normal = nrm; return true; }
            return false;
        }
        int hs = size >> 1;
        vec3 local = q - vec3(origin);
        ivec3 ci = ivec3(greaterThanEqual(local, vec3(float(hs))));
        int c = ci.z * 4 + ci.y * 2 + ci.x;
        if ((cm & (1u << c)) == 0u) return false;
        node = cb + c;
        origin = origin + ci * hs;
        size = hs;
    }
    return false;
}

void main() {
    vec2 uv = vUV * 2.0 - 1.0;
    uv.x *= uResolution.x / uResolution.y;
    uv *= tan(radians(uFov) * 0.5);

    vec3 ro = uCamPos;
    vec3 rd = normalize(uCamFwd + uv.x * uCamRight + uv.y * uCamUp);

    // ---- 保护近零方向分量，防止 inf/nan ----
    vec3 rds = rd;
    if (abs(rds.x) < 1e-10) rds.x = 1e-10;
    if (abs(rds.y) < 1e-10) rds.y = 1e-10;
    if (abs(rds.z) < 1e-10) rds.z = 1e-10;

    // ---- 命中根节点 AABB ----
    float tmin, tmax;
    vec3 aabb_eps = vec3(1e-4);
    if (!HitAABB(ro, rds, uWorldMin - aabb_eps, uWorldMax + aabb_eps, tmin, tmax)) {
        FragColor = vec4(Sky(rd), 1.0);
        return;
    }

    float t = max(tmin, 0.0) + 1e-4;

    // ---- DDA 遍历 + 八叉树查询 ----
    vec3 gpos = (ro + rds * t) - uWorldMin;
    ivec3 g = ivec3(floor(gpos));
    g = clamp(g, ivec3(0), uGridSize - 1);

    ivec3 step = ivec3(sign(rds));

    vec3 nextBoundary = uWorldMin + vec3(g) + vec3(max(step, 0));
    vec3 tMax = (nextBoundary - ro) / rds;
    vec3 tDelta = abs(1.0 / rds);

    for (int iter = 0; iter < 2048; iter++) {
        vec3 color, normal;
        if (OctreeQuery(vec3(g) + 0.5, color, normal)) {
            // ---- 着色 ----
            vec3 pos = uWorldMin + vec3(g) + 0.5;
            vec3 lightDir = normalize(vec3(0.5, 0.3, 0.7));
            vec3 ambient  = vec3(0.18, 0.18, 0.20);
            vec3 lightCol = vec3(0.95, 0.90, 0.85);
            float ndotl   = max(dot(normal, lightDir), 0.0);
            vec3  viewDir = normalize(-rds);
            vec3  halfVec = normalize(lightDir + viewDir);
            float spec    = pow(max(dot(normal, halfVec), 0.0), 32.0);

            float shad = 1.0;
            if (ndotl > 0.0) {
                vec3 spos = pos + normal * 0.1;
                for (int s = 0; s < 16; s++) {
                    spos += lightDir * 2.0;
                    ivec3 sg = ivec3(floor(spos - uWorldMin));
                    if (sg.x < 0 || sg.x >= uGridSize.x ||
                        sg.y < 0 || sg.y >= uGridSize.y ||
                        sg.z < 0 || sg.z >= uGridSize.z) break;
                    vec3 sc, sn;
                    if (OctreeQuery(vec3(sg) + 0.5, sc, sn)) { shad = 0.0; break; }
                }
            }

            vec3 final = color * (ambient + lightCol * ndotl * shad)
                        + vec3(1.0) * spec * 0.25 * shad;
            FragColor = vec4(final, 1.0);
            return;
        }

        // DDA 步进
        if (tMax.x < tMax.y) {
            if (tMax.x < tMax.z) {
                t = tMax.x;
                g.x += step.x;
                tMax.x += tDelta.x;
            } else {
                t = tMax.z;
                g.z += step.z;
                tMax.z += tDelta.z;
            }
        } else {
            if (tMax.y < tMax.z) {
                t = tMax.y;
                g.y += step.y;
                tMax.y += tDelta.y;
            } else {
                t = tMax.z;
                g.z += step.z;
                tMax.z += tDelta.z;
            }
        }

        if (t > tmax - 1e-4) break;
        if (any(lessThan(g, ivec3(0))) || any(greaterThanEqual(g, uGridSize))) break;
    }

    FragColor = vec4(Sky(rd), 1.0);
}
)glsl";

// ==========================================================================
// 着色器编译辅助函数
// ==========================================================================

static void CheckShader(GLuint shader) {
    GLint ok = 0; glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char buf[512]; GLsizei len = 0;
        glGetShaderInfoLog(shader, 512, &len, buf);
        std::cerr << "着色器编译错误:\n" << buf << std::endl;
    }
}

static void CheckProgram(GLuint prog) {
    GLint ok = 0; glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char buf[512]; GLsizei len = 0;
        glGetProgramInfoLog(prog, 512, &len, buf);
        std::cerr << "程序链接错误:\n" << buf << std::endl;
    }
}

static GLuint CreateProgram(const char* vert, const char* frag) {
    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vert, nullptr);
    glCompileShader(vs);
    CheckShader(vs);

    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &frag, nullptr);
    glCompileShader(fs);
    CheckShader(fs);

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    CheckProgram(prog);

    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}
