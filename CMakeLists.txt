cmake_minimum_required(VERSION 3.15)
project(RayCastingGL)

set(CMAKE_CXX_STANDARD 17)

if(MSVC)
    add_compile_options("/utf-8")
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/glfw/CMakeLists.txt")
    add_subdirectory(glfw)
else()
    include(FetchContent)
    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.3.8
    )
    set(GLFW_BUILD_EXAMPLES OFF  CACHE BOOL "")
    set(GLFW_BUILD_TESTS    OFF  CACHE BOOL "")
    set(GLFW_BUILD_DOCS     OFF  CACHE BOOL "")
    FetchContent_MakeAvailable(glfw)
endif()

find_package(OpenGL REQUIRED)

add_executable(RayCastingGL
    main.cpp
    vec3.h opengl_loader.h camera.h voxel_grid.h octree.h shader.h gl_utils.h
)

source_group("源文件" FILES main.cpp)
source_group("头文件" FILES
    vec3.h opengl_loader.h camera.h voxel_grid.h octree.h shader.h gl_utils.h
)

target_link_libraries(RayCastingGL PRIVATE glfw OpenGL::GL)
