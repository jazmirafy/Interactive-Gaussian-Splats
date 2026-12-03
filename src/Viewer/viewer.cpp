
#include "Viewer.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>

#include <utility>
#include <algorithm>
#pragma comment(lib, "opengl32.lib")




void Viewer::UpdateViewerSettings(GLFWwindow* window, ViewerSettings& settings, float deltaTime)
{

    // Update Speed...
    const float speed = 0.5f * deltaTime;


    // === Scale === //
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS)
    {
        settings.scaleMultiplier += speed;
    }
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS)
    {
        settings.scaleMultiplier -= speed;
    }
    settings.scaleMultiplier = std::clamp(
        settings.scaleMultiplier,
        settings.scaleMin,
        settings.scaleMax);

    // === Opacity === //
    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS)
    {
        settings.opacityMultiplier += speed;
    }
    if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS)
    {
        settings.opacityMultiplier -= speed;
    }
    settings.opacityMultiplier = std::clamp(
        settings.opacityMultiplier,
        settings.opacityMin,
        settings.opacityMax);

    // === Reset === //
    if (glfwGetKey(window, GLFW_KEY_0) == GLFW_PRESS)
    {
        settings = ViewerSettings{};
    }

}





