# 基于八叉树的体素光线投射（Voxel Ray Casting with Octree）

一个用 C++17 + OpenGL 3.3 Core + GLSL 实现的体素光线投射 Demo：CPU 端把 `512³` 体素场景压成紧凑的八叉树，上传到 GPU 的 Buffer Texture；渲染时只画一个全屏四边形，每个像素都在片元着色器里完成求交、DDA 遍历、八叉树查询与着色。**没有任何三角形几何体**，画面完全由片元着色器逐像素算出来。

![运行效果](screenshot.png)

## 特性

- **八叉树压缩**：`512³` 场景约 134 万实体体素，只占总体积的 1%；构建后约 337 万节点，每节点 16 字节，整棵树约 52 MB
- **紧凑数据布局**：节点用 4 个 `uint32` 打包颜色（RGBA8）、法线（3×s8）与子节点信息，直接按 `GL_RGBA32UI` 的 texel 对齐
- **GPU 直接随机访问**：八叉树以 Buffer Texture（`GL_TEXTURE_BUFFER` + `usamplerBuffer` / `texelFetch`）的形式常驻显存，无需拷贝到普通纹理
- **逐像素光线投射**：AABB 求交 + 3D DDA 步进，每个体素用八叉树从根节点逐层定位
- **体素着色**：用中央差分预计算体素法线，Blinn-Phong 光照 + 16 步硬阴影 + 天空渐变
- **零第三方图形依赖**：除 GLFW 外，OpenGL 常量与函数指针全部手写加载（`opengl_loader.h`），不依赖 GLEW / Glad / GLAD
- **交互式轨道相机**：鼠标拖拽旋转、滚轮缩放，视角变化实时重新投射

## 渲染流程

```mermaid
flowchart LR
    A["GenerateScene<br/>生成 512³ 体素场景"] --> B["Octree::Build<br/>递归构建八叉树"]
    B --> C["CreateOctreeBuffer<br/>上传 Buffer Texture"]
    C --> D["片元着色器<br/>全屏四边形逐像素投射"]
    D --> E["DDA + OctreeQuery<br/>定位命中的体素"]
    E --> F["法线 / 光照 / 阴影<br/>输出颜色"]
```

1. **场景生成**（`voxel_grid.h`）：用球体、立方体、圆环等体素化辅助函数拼出一座幻想风格的神庙（台阶、立柱、水晶、悬浮光球等）
2. **八叉树构建**（`octree.h`）：自顶向下递归，全空的区域直接剪枝；叶节点打包颜色与法线
3. **上传 GPU**（`gl_utils.h`）：节点数组原样写入 `GL_TEXTURE_BUFFER`，绑定为 `GL_RGBA32UI`
4. **片元着色器**（`shader.h`）：由相机参数生成光线 → 与场景 AABB 求交 → 3D DDA 在体素网格中步进，每一步调用 `OctreeQuery` 判断是否命中 → 命中则计算光照与阴影，未命中或步出边界则输出天空色

### 八叉树节点结构

每个节点 16 字节（4 × `uint32`），与着色器中的 `uvec4` 一一对应：

```cpp
struct OctreeNode {
    int32_t  child_base;  // 内部节点：8 个连续子节点槽的起始索引；叶节点：-1
    uint32_t child_mask;  // 内部节点：低 8 位标记哪些子节点存在；实体叶节点：0xFF；空叶节点：0
    uint32_t color;       // 叶节点颜色 RGBA8
    uint32_t normal;      // 叶节点法线，3 × s8 打包
};
```

- **内部节点**：`child_base` 指向一段连续存放的 8 个子节点槽；`child_mask` 第 `i` 位为 1 表示八分体 `i` 存在
- **实体叶节点**：`child_base == -1` 且 `child_mask != 0`
- **空叶节点**：`child_base == -1` 且 `child_mask == 0`（仅作占位）

构建时子节点按"父节点占位 → 写入 8 个连续槽"的方式排布，因此着色器只需 `node = child_base + 子节点编号` 即可一步走到子节点。

### 八叉树查询（GPU）

`OctreeQuery` 从根节点出发，按坐标落入的八分体选择子节点，最多下降 10 层（512 = 2⁹，根 + 9 次分裂）到达实体叶节点，返回其颜色与法线。

## 快速开始

### 环境要求

- C++17 编译器（Windows 下实测 MSVC / Visual Studio，其他平台需支持 CMake 的 C++17 工具链）
- CMake ≥ 3.15
- 支持 OpenGL 3.3 Core Profile 的显卡与驱动
- GLFW 3.3.8：无需手动安装，CMake 会自动通过 `FetchContent` 拉取（首次配置需联网）；如果项目根目录下已存在 `glfw/` 子目录，则直接使用本地的 GLFW

### 构建运行

```bash
# 在项目根目录（含 CMakeLists.txt 和 README.md 的目录）执行
cmake -S . -B build
cmake --build build --config Release

# Windows (Visual Studio 生成器)
.\build\Release\RayCastingGL.exe
```

Linux / macOS 使用默认生成器时，可执行文件通常位于 `build/RayCastingGL`。

启动后控制台会输出 OpenGL / GLSL 版本、场景生成进度与八叉树节点数，随后弹出 1600×900 的渲染窗口。

## 操作方式

| 操作 | 效果 |
| --- | --- |
| 左键按住拖拽 | 环绕旋转视角（方位角 / 俯仰角，俯仰限制约 ±69°） |
| 滚轮 | 拉近 / 推远（距离限制 10 ~ 500） |
| 关闭窗口 | 退出 |

## 项目结构

```text
.
├── CMakeLists.txt      # 构建配置：拉取 GLFW（或使用本地 glfw/）、链接 OpenGL
├── main.cpp            # 入口：窗口、输入回调、构建八叉树、渲染主循环
├── voxel_grid.h        # 体素网格与场景生成（球 / 盒 / 圆环等体素化工具）
├── octree.h            # 八叉树节点结构、递归构建、法线计算与打包
├── shader.h            # GLSL 源码（全屏顶点着色器 + 光线投射片元着色器）与编译辅助
├── gl_utils.h          # 八叉树 Buffer Texture 上传、全屏四边形 VAO
├── camera.h            # 轨道相机与交互状态
├── opengl_loader.h     # 手写 OpenGL 3.3 常量与函数指针加载器
├── vec3.h              # 极简向量类型
└── screenshot.png      # 运行截图
```

## 实现说明与已知限制

- **网格尺寸固定为 512**：`main.cpp` 中 `gridSize = 512`，需为 2 的幂；着色器里八叉树下降循环层数按 10 层写死，改成其他尺寸时需同步调整
- **当前是"八叉树编码 + 逐体素 DDA"**：每个 DDA 步都从根到叶查询一次，八叉树在这里用于紧凑存储与 GPU 内随机访问，**尚未利用节点空间范围做整块空区域跳跃**；若要进一步提速，可让节点携带包围盒范围，在 DDA 中遇到空节点时直接跳到其边界（层级 DDA / 稀疏跳跃）
- **八叉树在 CPU 上单线程构建**：空区域检测 `IsRegionEmpty` 逐体素扫描，构建 `512³` 场景约需数秒；可改用逐层降采样标记或并行构建优化
- **每个内部节点的 8 个子节点槽是完整分配的**（含空占位），因此节点数（约 337 万）多于实体体素（约 134 万）；若追求更小内存，可改成仅紧凑存储存在的子节点并配合位运算索引
- **着色为简单经验模型**：单一方向光 + 16 步硬阴影，无环境光遮蔽、软阴影与材质区分
- **场景为硬编码程序化生成**：尚未支持加载外部体素文件（如 `.vox`）
- 光线投射在片元着色器中进行，分辨率提高或相机贴近表面时像素开销会上升
