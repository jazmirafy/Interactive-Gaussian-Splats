#include "ScreenSpace.h"

#include <cmath>
#include <limits>

void ScreenSpace::update(const glm::mat4& view, const glm::mat4& projection, int viewportWidth, int viewportHeight, float nearPlane)
{
    viewMatrix = view;
    inverseViewRotation = glm::transpose(glm::mat3(view));
    this->nearPlane = nearPlane;

    // Extract the negative Z row for direct depth calculations
    depthRow = -glm::vec4(view[0][2], view[1][2], view[2][2], view[3][2]);

    // Calculate focal lengths in pixels
    focalX = glm::abs(projection[0][0]) * viewportWidth * 0.5f;
    focalY = glm::abs(projection[1][1]) * viewportHeight * 0.5f;
    maxFocalLength = glm::max(focalX, focalY);

    valid = viewportWidth > 0 && viewportHeight > 0 &&
        nearPlane > 0.0f && std::isfinite(nearPlane) &&
        focalX > 0.0f && focalY > 0.0f &&
        std::isfinite(focalX) && std::isfinite(focalY);
}

float ScreenSpace::estimateSphereRadius(const glm::vec3& center, float sphereRadius) const
{
    const float infinity = std::numeric_limits<float>::infinity();

    if (!valid || !std::isfinite(sphereRadius) || sphereRadius < 0.0f)
    {
        return infinity;
    }

    // Calculate camera-space depth
    float depth = glm::dot(depthRow, glm::vec4(center, 1.0f));

    // Avoid unreliable near-plane projections
    if (!std::isfinite(depth) || depth - sphereRadius <= nearPlane)
    {
        return infinity;
    }

    return maxFocalLength * sphereRadius / depth;
}

float ScreenSpace::estimateEllipsoidRadius(const glm::vec3& center, float sphereRadius, const glm::mat3& covariance, float cutoff) const
{
    const float infinity = std::numeric_limits<float>::infinity();

    if (!valid || !std::isfinite(sphereRadius) || sphereRadius < 0.0f ||
        !std::isfinite(cutoff) || cutoff < 0.0f)
    {
        return infinity;
    }

    // Transform center into camera space
    glm::vec3 viewPosition = glm::vec3(viewMatrix * glm::vec4(center, 1.0f));
    float depth = -viewPosition.z;

    if (!std::isfinite(depth) || depth - sphereRadius <= nearPlane)
    {
        return infinity;
    }

    // Calculate perspective projection Jacobian rows
    float invDepth = 1.0f / depth;
    float invDepthSquared = invDepth * invDepth;

    glm::vec3 jacobianX(focalX * invDepth, 0.0f, focalX * viewPosition.x * invDepthSquared);
    glm::vec3 jacobianY(0.0f, focalY * invDepth, focalY * viewPosition.y * invDepthSquared);

    // Transform Jacobian rows into world space
    glm::vec3 worldJacobianX = inverseViewRotation * jacobianX;
    glm::vec3 worldJacobianY = inverseViewRotation * jacobianY;

    // Calculate projected 2D covariance
    glm::vec3 covarianceX = covariance * worldJacobianX;
    glm::vec3 covarianceY = covariance * worldJacobianY;

    float a = glm::dot(worldJacobianX, covarianceX);
    float b = glm::dot(worldJacobianX, covarianceY);
    float c = glm::dot(worldJacobianY, covarianceY);

    if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(c))
    {
        return infinity;
    }

    // Calculate largest eigenvalue of projected covariance
    float discriminant = glm::sqrt(glm::max((a - c) * (a - c) + 4.0f * b * b, 0.0f));
    float maxEigenvalue = glm::max(0.5f * (a + c + discriminant), 0.0f);

    float radius = cutoff * glm::sqrt(maxEigenvalue);
    return std::isfinite(radius) ? radius : infinity;
}