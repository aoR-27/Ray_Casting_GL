// ==========================================================================
// 体素光线投射器 — 基于八叉树的 GLSL 体素光线投射
// ==========================================================================

#include "opengl_loader.h"
#include "camera.h"
#include "voxel_grid.h"
#include "octree.h"
#include "shader.h"
#include "gl_utils.h"

// ==========================================================================
// 主函数
// ==========================================================================

int main() {
#ifdef _WIN32
    system("chcp 65001 > nul");
#endif

    glfwSetErrorCallback([](int, const char* desc) {
        std::cerr << "GLFW 错误: " << desc << std::endl;
    });

    if (!glfwInit()) {
        std::cerr << "GLFW 初始化失败" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1600, 900, "Voxel Ray Casting (Octree)", nullptr, nullptr);
    if (!window) {
        std::cerr << "窗口创建失败" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!LoadGLFunctions()) {
        std::cerr << "OpenGL 函数加载失败" << std::endl;
        glfwTerminate();
        return -1;
    }

    const GLubyte* ver = glGetString(GL_VERSION);
    const GLubyte* slv = glGetString(GL_SHADING_LANGUAGE_VERSION);
    std::cout << "OpenGL: " << (ver ? (const char*)ver : "?") << std::endl;
    std::cout << "GLSL:   " << (slv ? (const char*)slv : "?") << std::endl;

    // ---- 状态与交互 ----
    AppState state;
    glfwSetWindowUserPointer(window, &state);

    glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int btn, int action, int) {
        auto* s = (AppState*)glfwGetWindowUserPointer(w);
        if (btn == GLFW_MOUSE_BUTTON_LEFT) {
            s->dragging = (action == GLFW_PRESS);
            glfwGetCursorPos(w, &s->lastMX, &s->lastMY);
        }
    });

    glfwSetCursorPosCallback(window, [](GLFWwindow* w, double x, double y) {
        auto* s = (AppState*)glfwGetWindowUserPointer(w);
        if (!s->dragging) return;
        double dx = x - s->lastMX, dy = y - s->lastMY;
        s->lastMX = x; s->lastMY = y;
        s->camera.azimuth   -= (float)dx * 0.005f;
        s->camera.elevation  = std::max(-1.2f,
            std::min(1.2f, s->camera.elevation + (float)dy * 0.005f));
    });

    glfwSetScrollCallback(window, [](GLFWwindow* w, double, double yoff) {
        auto* s = (AppState*)glfwGetWindowUserPointer(w);
        s->camera.distance = std::max(10.0f,
            std::min(500.0f, s->camera.distance - (float)yoff * 3.0f));
    });

    // ---- 阶段 1 & 2：生成体素场景 + 构建八叉树 ----
    int gridSize = 512;
    std::cerr << "正在生成体素场景 (" << gridSize << "^3)..." << std::endl;
    VoxelGrid grid = GenerateScene(gridSize);

    std::cerr << "正在构建八叉树..." << std::endl;
    Octree octree;
    octree.Build(grid);
    std::cerr << "八叉树节点数: " << octree.Nodes().size() << std::endl;

    std::cerr << "正在上传八叉树到 GPU..." << std::endl;
    GLuint octreeTex = CreateOctreeBuffer(octree);

    // ---- 编译着色器 ----
    std::cerr << "正在编译着色器..." << std::endl;
    GLuint program = CreateProgram(kVertSrc, kFragSrc);
    glUseProgram(program);

    GLuint vao = CreateFullscreenQuad();

    // ---- Uniform 绑定 ----
    glUniform1i(glGetUniformLocation(program, "uOctree"), 0);  // 纹理单元 0

    GLint uCamPos   = glGetUniformLocation(program, "uCamPos");
    GLint uCamRight = glGetUniformLocation(program, "uCamRight");
    GLint uCamUp    = glGetUniformLocation(program, "uCamUp");
    GLint uCamFwd   = glGetUniformLocation(program, "uCamFwd");
    GLint uFov      = glGetUniformLocation(program, "uFov");
    GLint uRes      = glGetUniformLocation(program, "uResolution");
    GLint uRootNode = glGetUniformLocation(program, "uRootNode");
    GLint uGridSize = glGetUniformLocation(program, "uGridSize");
    GLint uWorldMin = glGetUniformLocation(program, "uWorldMin");
    GLint uWorldMax = glGetUniformLocation(program, "uWorldMax");

    float fov      = 40.0f;
    float halfGrid = gridSize * 0.5f;

    std::cerr << "就绪！左键拖拽旋转视角，滚轮缩放。" << std::endl;

    // ---- 主渲染循环 ----
    while (!glfwWindowShouldClose(window)) {
        vec3 pos, fwd, right, up;
        state.camera.GetFrame(pos, fwd, right, up);

        int fbW, fbH;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        glViewport(0, 0, fbW, fbH);

        glUniform3f(uCamPos,   (float)pos.x(),   (float)pos.y(),   (float)pos.z());
        glUniform3f(uCamRight, (float)right.x(),  (float)right.y(),  (float)right.z());
        glUniform3f(uCamUp,    (float)up.x(),     (float)up.y(),     (float)up.z());
        glUniform3f(uCamFwd,   (float)fwd.x(),    (float)fwd.y(),    (float)fwd.z());
        glUniform1f(uFov, fov);
        glUniform2f(uRes, (float)fbW, (float)fbH);
        glUniform1i(uRootNode, octree.RootIndex());
        glUniform3i(uGridSize, gridSize, gridSize, gridSize);
        glUniform3f(uWorldMin, -halfGrid, -halfGrid, -halfGrid);
        glUniform3f(uWorldMax,  halfGrid,  halfGrid,  halfGrid);

        // 绑定八叉树 Buffer Texture 到纹理单元 0
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_BUFFER, octreeTex);

        glClearColor(0.5f, 0.7f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
