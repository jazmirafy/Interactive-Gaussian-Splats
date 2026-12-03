cmake_minimum_required(VERSION 3.25)

project(InteractiveGaussianSplats
VERSION 1.0.0
LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)

add_executable(InteractiveGaussianSplats
src/main.cpp
    src/gaussian/Gaussian.cpp
    src/gaussian/PlyLoader.cpp
    src/render/GaussianRenderer.cpp
    src/render/ShaderProgram.cpp
    src/optimization/Frustum.cpp
    src/optimization/GaussianVisibility.cpp
    src/optimization/ScreenSpace.cpp
    src/optimization/RenderBenchmark.cpp
    src/DepthSort/DepthSortingAndTransparency.cpp
    src/Camera/camera.cpp
    src/Camera/cameraController.cpp
    src/Viewer/viewer.cpp
)

target_include_directories(InteractiveGaussianSplats PRIVATE src)

target_compile_definitions(InteractiveGaussianSplats PRIVATE
    IGS_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders"
    IGS_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

add_custom_command(TARGET InteractiveGaussianSplats POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:InteractiveGaussianSplats>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/sample.ply"
        "$<TARGET_FILE_DIR:InteractiveGaussianSplats>/assets/sample.ply"
    VERBATIM
)

target_link_libraries(InteractiveGaussianSplats PRIVATE
glfw
glm::glm
imgui::imgui
    glad::glad
)

# Visibility and optimization testing
add_executable(OptimizationTests
    tests/OptimizationTests.cpp
    src/optimization/Frustum.cpp
    src/optimization/GaussianVisibility.cpp
    src/optimization/ScreenSpace.cpp
)

target_include_directories(OptimizationTests PRIVATE
    src
)

target_link_libraries(OptimizationTests PRIVATE
    glm::glm
)
