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
void Camera::Reset()
{
    position = glm::vec3(0.0f);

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
    width = std::max(1, width);
    height = std::max(1, height);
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