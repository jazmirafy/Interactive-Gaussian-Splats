
#include "CameraController.h"





void CameraController::Update(Camera& camera, const CameraInput& input, float deltaTime)
{
    if (input.reset)
    {
        camera.Reset();
        return;
    }

    UpdateRotation(camera, input);
    UpdateMovement(camera, input, deltaTime);
}


void CameraController::UpdateMovement(Camera& camera, const CameraInput& input, float deltaTime)
{
    glm::vec3 direction(0.0f);

    const glm::vec3 forward =   camera.GetForward();
    const glm::vec3 right =     camera.GetRight();
    const glm::vec3 up          (0.0f, 1.0f, 0.0f);

    if (input.moveForward)  { direction += forward; }
    if (input.moveBackward) { direction -= forward; }
    if (input.moveRight)    { direction += right; }
    if (input.moveLeft)     { direction -= right; }
    if (input.moveUp)       { direction += up; }
    if (input.moveDown)     { direction -= up; }

    if (glm::length(direction) > 0.00001f)
    {
        direction = glm::normalize(direction);
    }

    camera.Move(direction * movementSpeed * deltaTime);
}



void CameraController::UpdateRotation(Camera& camera, const CameraInput& input)
{
    if (!input.rotateCamera)
    {
        return;
    }

    float yawDelta = input.mouseDeltaX * mouseSensitivity;
    float pitchDelta = -input.mouseDeltaY * mouseSensitivity;

    camera.Rotate(yawDelta, pitchDelta);
}


