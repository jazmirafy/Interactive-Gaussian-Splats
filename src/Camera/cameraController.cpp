#include "CameraController.h"
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>

#include <utility>
#include <algorithm>
#pragma comment(lib, "opengl32.lib")


void CameraController::Update(Camera& camera, const CameraInput& input, float deltaTime)
{
    if (input.reset)
    {
        camera.Reset();
        return;
    }
    if (input.toggleOrbit) camera.SetOrbitMode(!camera.IsOrbitMode());

    if (input.orbitDrag)
    {
        if (!camera.IsOrbitMode()) camera.Rotate(input.mouseDeltaX * mouseSensitivity, -input.mouseDeltaY * mouseSensitivity);
        else camera.Orbit(input.mouseDeltaX, input.mouseDeltaY, mouseSensitivity);
    }
    if (input.panDrag) camera.Pan(input.mouseDeltaX, input.mouseDeltaY);
    if (input.wheelDelta != 0.0f) camera.Zoom(input.wheelDelta, movementSpeed);

    glm::vec3 direction(0.0f);
    const glm::vec3 forward = camera.GetForward();
    const glm::vec3 right = camera.GetRight();
    const glm::vec3 up(0.0f, 1.0f, 0.0f);
    if (input.moveForward) direction += forward;
    if (input.moveBackward) direction -= forward;
    if (input.moveRight) direction += right;
    if (input.moveLeft) direction -= right;
    if (input.moveUp) direction += up;
    if (input.moveDown) direction -= up;

    const float directionLength = glm::length(direction);
    if (directionLength > 0.00001f)
    {
        if (camera.IsOrbitMode()) camera.SetOrbitMode(false);
        direction /= directionLength;
        const float speedMultiplier = input.fastMove ? 10.0f : (input.slowMove ? 0.1f : 1.0f);
        camera.Move(direction * movementSpeed * speedMultiplier * deltaTime);
    }
}




void CameraController::UpdateCameraInput(GLFWwindow* window, CameraInput& input)
{

    input.moveForward = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
    input.moveBackward = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
    input.moveLeft = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
    input.moveRight = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;
    input.moveUp = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
    input.moveDown = glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS;
    input.reset = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
    const bool leftDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    const bool rightDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    input.orbitDrag = leftDown;
    input.panDrag = rightDown;
    input.fastMove = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
    input.slowMove = glfwGetKey(window, GLFW_KEY_LEFT_ALT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT_ALT) == GLFW_PRESS;
    const bool toggleDown = glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS;
    input.toggleOrbit = toggleDown && !wasToggleDown;
    wasToggleDown = toggleDown;
    double mouseX = 0.0, mouseY = 0.0;


    glfwGetCursorPos(window, &mouseX, &mouseY);
    if ((leftDown || rightDown) && wasDragging)
    {
        input.mouseDeltaX = static_cast<float>(mouseX - previousMouseX);
        input.mouseDeltaY = static_cast<float>(mouseY - previousMouseY);
    }
    previousMouseX = mouseX;
    previousMouseY = mouseY;
    wasDragging = leftDown || rightDown;
    input.wheelDelta = pendingScroll;
    pendingScroll = 0.0f;


}