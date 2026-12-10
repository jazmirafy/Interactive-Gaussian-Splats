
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
        settings.AddTo__ScaleMultiplier(speed);
    }
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS)
    {
        settings.AddTo__ScaleMultiplier(-speed);
    }

    // === Opacity === //
    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS)
    {
        settings.AddTo__OpacityMultiplier(speed);
    }
    if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS)
    {
        settings.AddTo__OpacityMultiplier(-speed);
    }

    // === Reset === //
    if (glfwGetKey(window, GLFW_KEY_0) == GLFW_PRESS)
    {
        settings = ViewerSettings{};
    }

}





