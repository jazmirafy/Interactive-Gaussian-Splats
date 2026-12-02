#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>



// ====== General Camera Methods ====== //
#pragma region 

void Camera::Move(const glm::vec3& offset)
{
    position += offset;
}
void Camera::Rotate(float yaw_, float pitch_)
{
    yaw += yaw_;
    pitch += pitch_;

    // Prevent camera from flipping vertically.
    pitch = std::clamp(pitch, -89.0f, 89.0f);
    UpdateCameraVectors();
}
void Camera::SetOrbitTarget(const glm::vec3& target)
{
    orbitTarget = target;
    orbitDistance = std::max(0.05f, glm::length(position - orbitTarget));
}
void Camera::Orbit(float mouseDeltaX, float mouseDeltaY, float sensitivity)
{
    if (!orbitMode) return;
    Rotate(mouseDeltaX * sensitivity, -mouseDeltaY * sensitivity);
    position = orbitTarget - GetForward() * orbitDistance;
}
void Camera::Pan(float mouseDeltaX, float mouseDeltaY)
{
    const float viewportHeight = static_cast<float>(std::max(1, height));
    const float worldPerPixel = 2.0f * orbitDistance * std::tan(glm::radians(fov) * 0.5f) / viewportHeight;
    const glm::vec3 offset = (-GetRight() * mouseDeltaX + GetUp() * mouseDeltaY) * worldPerPixel;
    position += offset;
    orbitTarget += offset;
}
void Camera::Zoom(float wheelDelta, float flySpeed)
{
    if (orbitMode)
    {
        orbitDistance = std::clamp(orbitDistance * std::exp(-wheelDelta * 0.16f), 0.02f, 1.0e6f);
        position = orbitTarget - GetForward() * orbitDistance;
    }
    else
    {
        position += GetForward() * (wheelDelta * flySpeed * 0.2f);
    }
}
void Camera::SetOrbitMode(bool enabled)
{
    if (enabled == orbitMode) return;
    orbitMode = enabled;
    if (orbitMode)
    {
        orbitTarget = position + GetForward() * orbitDistance;
        orbitDistance = std::max(0.05f, glm::length(position - orbitTarget));
    }
}
bool Camera::IsOrbitMode() const { return orbitMode; }
void Camera::Reset()
{
    position = glm::vec3(0.0f);
    orbitTarget = glm::vec3(0.0f);
    orbitDistance = 3.0f;
    orbitMode = true;

    yaw = -90.0f;
    pitch = 0.0f;

    near = 0.05f;
    far = 100.0f;

    fov = 60.0f;

    UpdateCameraVectors();
}

#pragma endregion




// ====== General Camera Methods ====== //
#pragma region 

void Camera::SetFOV(float fov_)
{
    fov = fov_;
}
void Camera::SetViewport(int width, int height)
{
    this->width = std::max(1, width);
    this->height = std::max(1, height);
}
void Camera::SetClipPlanes(float nearValue, float farValue)
{
    if (nearValue > 0.0f && farValue > nearValue)
    {
        near = nearValue;
        far = farValue;
    }
}

#pragma endregion




// ====== Camera Vector Method ====== //
#pragma region

void Camera::UpdateCameraVectors()
{
    float yawRadians = glm::radians(yaw);
    float pitchRadians = glm::radians(pitch);

    forward.x = std::cos(yawRadians) * std::cos(pitchRadians);
    forward.y = std::sin(pitchRadians);
    forward.z = std::sin(yawRadians) * std::cos(pitchRadians);

    forward = glm::normalize(forward);
}

#pragma endregion




// ====== Get Methods ====== //
#pragma region 

glm::mat4 Camera::GetViewMatrix() const
{
    return glm::lookAt(position, position + GetForward(), up);
}
glm::mat4 Camera::GetProjectionMatrix() const
{
    float aspectRatio = static_cast<float>(width) / static_cast<float>(height);
    return glm::perspective(glm::radians(fov), aspectRatio, near, far);
}
glm::mat4 Camera::GetViewProjectionMatrix() const
{
    return GetProjectionMatrix() * GetViewMatrix();
}

glm::vec3 Camera::GetForward() const
{
    float yawRadians = glm::radians(yaw);
    float pitchRadians = glm::radians(pitch);

    glm::vec3 forward;

    forward.x = std::cos(yawRadians) * std::cos(pitchRadians);
    forward.y = std::sin(pitchRadians);
    forward.z = std::sin(yawRadians) * std::cos(pitchRadians);

    return glm::normalize(forward);
}
glm::vec3 Camera::GetRight() const
{
    return glm::normalize(glm::cross(GetForward(), up));
}
glm::vec3 Camera::GetUp() const
{
    return glm::normalize( glm::cross(GetRight(), GetForward()));
}

#pragma endregion




// ====== Variable Get Methods ====== //
#pragma region

glm::vec3 Camera::GetPosition() const { return position;}

float Camera::GetFOV() const { return fov; }

float Camera::GetYaw() const { return yaw; }
float Camera::GetPitch() const { return pitch; }
float Camera::GetNearPlane() const { return near; }
float Camera::GetFarPlane() const { return far; }

int Camera::GetViewportWidth() const { return width; }
int Camera::GetViewportHeight() const { return height; }

#pragma endregion
