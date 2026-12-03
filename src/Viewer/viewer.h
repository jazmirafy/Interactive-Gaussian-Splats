#pragma once

#include <vector>

#include "../Camera/camera.h"
#include "../Camera/cameraController.h"
#include "ViewerSettings.h"

//#include <GLFW/glfw3.h>
struct GLFWwindow;




class Viewer
{
public:
    Viewer() = default;

    static void UpdateViewerSettings(GLFWwindow* window, ViewerSettings& settings, float deltaTime);

private:

    //const float updateSpeed = 0.5f;

};