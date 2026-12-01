
#include <GLFW/glfw3.h>

#include <iostream>
#include <algorithm>

#include "Viewer/Viewer.h"




double lastMouseX = 0.0;
double lastMouseY = 0.0;
bool wasRotating = false;



CameraInput getCameraInput(GLFWwindow* window)
{

    CameraInput input;

    input.moveForward = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
    input.moveBackward = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
    input.moveLeft = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
    input.moveRight = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;
    input.moveUp = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
    input.moveDown = glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS;
    input.reset = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;

    double mouseX;
    double mouseY;

    glfwGetCursorPos(window, &mouseX, &mouseY);
    input.rotateCamera = glfwGetMouseButton( window, GLFW_MOUSE_BUTTON_RIGHT ) == GLFW_PRESS;

    if (input.rotateCamera && wasRotating)
    {
        input.mouseDeltaX = static_cast<float>(mouseX - lastMouseX);
        input.mouseDeltaY = static_cast<float>(mouseY - lastMouseY);
    }

    lastMouseX = mouseX;
    lastMouseY = mouseY;

    wasRotating = input.rotateCamera;

    return input;
}


int main()
{

    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }


    // COnfig...
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

    glfwWindowHint(GLFW_DEPTH_BITS, 24);



    // Create a window
    GLFWwindow* window = glfwCreateWindow(
        1280,
        720,
        "Interactive Gaussian Splats",
        nullptr,
        nullptr
    );

    if (!window)
    {
        std::cerr << "Failed to create window\n";

        glfwTerminate();

        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);


    // Set viewer...
    Viewer viewer;
    viewer.Initialize();
    double lastTime = glfwGetTime();



    while (!glfwWindowShouldClose(window))
    {


        glfwPollEvents();
        double currentTime = glfwGetTime();
        float deltaTime = static_cast<float>( currentTime - lastTime );

        lastTime = currentTime;
        deltaTime = std::min(deltaTime, 0.1f);


        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(window, true);
            break;
        }

        // Get input...
        CameraInput input = getCameraInput(window);

        // Update our viewer...
        viewer.Update(input, deltaTime);
        viewer.Render();

        glfwSwapBuffers(window);
    }


    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}