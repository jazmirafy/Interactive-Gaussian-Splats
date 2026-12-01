#pragma once

#include <glm/glm.hpp>

class Camera
{
public:
    Camera() = default;

    // Camera transformation
    void Move(const glm::vec3& offset);
    void Rotate(float yawDelta, float pitchDelta);
    void Reset();

    // Camera settings
    void SetViewport(int width, int height);
    void SetFOV(float degrees);
    void SetClipPlanes(float nearPlane, float farPlane);

    // Camera matrices
    glm::mat4 GetViewMatrix() const;
    glm::mat4 GetProjectionMatrix() const;
    glm::mat4 GetViewProjectionMatrix() const;

    // Camera vectors
    glm::vec3 GetPosition() const;
    glm::vec3 GetForward() const;
    glm::vec3 GetRight() const;
    glm::vec3 GetUp() const;

    // Camera parameters
    float GetYaw() const;
    float GetPitch() const;
    float GetFOV() const;
    float GetNearPlane() const;
    float GetFarPlane() const;

    int GetViewportWidth() const;
    int GetViewportHeight() const;

private:

    // Transformation
    glm::vec3 position{ 0.0f, 0.0f, 0.0f };
    glm::vec3 forward{ 0.0f, 0.0f, -1.0f };
    glm::vec3 up{ 0.0f, 1.0f, 0.0f };
    float fov = 60.0f;

    float yaw = -90.0f;
    float pitch = 0.0f;

    float near = 0.05f;
    float far = 100.0f;

    // Viewport
    int width = 1280;
    int height = 720;

    // Helper Methods
    void UpdateCameraVectors();

};
