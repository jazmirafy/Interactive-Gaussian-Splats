#include "CameraController.h"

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
