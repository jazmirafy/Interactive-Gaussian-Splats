#pragma once

#include <glm/glm.hpp>

class ScreenSpace
{
public:
    void update(const glm::mat4& view, const glm::mat4& projection, int viewportWidth, int viewportHeight, float nearPlane);

    float estimateSphereRadius(const glm::vec3& center, float sphereRadius) const;
    float estimateEllipsoidRadius(const glm::vec3& center, float sphereRadius, const glm::mat3& covariance, float cutoff) const;

private:
    glm::mat4 viewMatrix{ 1.0f };
    glm::mat3 inverseViewRotation{ 1.0f };
    glm::vec4 depthRow{ 0.0f };
    float focalX = 0.0f;
    float focalY = 0.0f;
	float maxFocalLength = 0.0f;
    float nearPlane = 0.0f;
    bool valid = false;
};