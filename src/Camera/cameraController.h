#pragma once

#include <vector>

#include "../Camera/camera.h"
#include "../Camera/cameraController.h"

//#include <GLFW/glfw3.h>
struct GLFWwindow;

struct CameraInput
{
    // Movement input
    bool moveForward = false;
    bool moveBackward = false;
    bool moveLeft = false;
    bool moveRight = false;
    bool moveUp = false;
    bool moveDown = false;
    bool orbitDrag = false;
    bool panDrag = false;
    bool fastMove = false;
    bool slowMove = false;
    bool toggleOrbit = false;

    bool reset = false;
    bool rotateCamera = false;

    float mouseDeltaX = 0.0f;
    float mouseDeltaY = 0.0f;
    float wheelDelta = 0.0f;
    float mouseSensitivity = 0.25f;

};

class CameraController
{
public:
    void Update(Camera& camera, const CameraInput& input, float deltaTime);
    void UpdateCameraInput(GLFWwindow* window, CameraInput& input);

    float camSpeed = 5.0f;
    float mouseSensitivity = 0.1f;
    float movementSpeed = 2.0f;

    float pendingScroll = 0.0f;

private:
    bool wasToggleDown = false;
    bool wasDragging = false;

    float previousMouseX = 0;
    float previousMouseY = 0;


};
