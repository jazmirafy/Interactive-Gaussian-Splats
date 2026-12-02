
#pragma once

#include "Camera.h"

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

    float camSpeed = 5.0f;
    float mouseSensitivity = 0.1f;
    float movementSpeed = 2.0f;

private:

    void UpdateMovement(Camera& camera, const CameraInput& input, float deltaTime);
    void UpdateRotation(Camera& camera, const CameraInput& input);

};
