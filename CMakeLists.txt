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

add_executable(InteractiveGaussianSplats
src/main.cpp
 "src/Camera/camera.h" "src/Camera/camera.cpp" "src/Camera/cameraController.cpp" "src/Camera/cameraController.h" "src/Viewer/viewer.h" "src/Viewer/viewer.cpp" "src/Viewer/viewerSettings.h"  "src/Viewer/viewerUI.h")

target_link_libraries(InteractiveGaussianSplats PRIVATE
glfw
glm::glm
imgui::imgui
)
