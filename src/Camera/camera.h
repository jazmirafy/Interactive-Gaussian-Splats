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
    void SetOrbitTarget(const glm::vec3& target);
    void Orbit(float mouseDeltaX, float mouseDeltaY, float sensitivity = 0.25f);
    void Pan(float mouseDeltaX, float mouseDeltaY);
    void Zoom(float wheelDelta, float flySpeed);
    void SetOrbitMode(bool enabled);
    bool IsOrbitMode() const;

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
    glm::vec3 orbitTarget{ 0.0f };
    float orbitDistance{ 3.0f };
    bool orbitMode{ true };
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
