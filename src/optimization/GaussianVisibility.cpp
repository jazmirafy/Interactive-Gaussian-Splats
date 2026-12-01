#include "GaussianVisibility.h"

#include <chrono>
#include <limits>
#include <stdexcept>
#include <cmath>
#include <numeric>

GaussianBounds GaussianBounds::create(const glm::vec3& position, const glm::vec3& scale, const glm::mat3& covariance, float opacity)
{
    GaussianBounds bounds;
    bounds.position = position;
    bounds.covariance = covariance;
    bounds.opacity = opacity;
    // Store one-sigma bounding volumes
    bounds.sphereRadius = glm::max(scale.x, glm::max(scale.y, scale.z));

    bounds.aabbHalfExtents = glm::vec3(
        glm::sqrt(glm::max(covariance[0][0], 0.0f)),
        glm::sqrt(glm::max(covariance[1][1], 0.0f)),
        glm::sqrt(glm::max(covariance[2][2], 0.0f))
    );
    return bounds;
}

void GaussianVisibility::update(std::span<const GaussianBounds> gaussians, const glm::mat4& viewProjection, const VisibilitySettings& settings)
{
    if (settings.lodMode != LODMode::Disabled)
    {
        throw std::invalid_argument("LOD requires separate camera matrices and viewport dimensions.");
    }
    filterGaussians(gaussians, viewProjection, settings);
}

void GaussianVisibility::update(std::span<const GaussianBounds> gaussians, const glm::mat4& view, const glm::mat4& projection, int viewportWidth, int viewportHeight, float nearPlane, const VisibilitySettings& settings)
{
    if (settings.lodMode != LODMode::Disabled)
    {
        screenSpace.update(view, projection, viewportWidth, viewportHeight, nearPlane);
    }
    filterGaussians(gaussians, projection * view, settings);
}

void GaussianVisibility::filterGaussians(std::span<const GaussianBounds> gaussians, const glm::mat4& viewProjection, const VisibilitySettings& settings)
{
    if (gaussians.size() > std::numeric_limits<uint32_t>::max())
    {
        throw std::length_error("Gaussian count exceeds index capacity.");
    }
    if (!std::isfinite(settings.cutoff) || settings.cutoff < 0.0f)
    {
        throw std::invalid_argument("Invalid Gaussian cutoff.");
    }
    auto start = std::chrono::steady_clock::now();

    // Reset previous frame data
    visibleIndices.clear();
    visibleIndices.reserve(gaussians.size());
    stats = {};
    const bool enableFrustum = settings.cullingMode != CullingMode::Disabled;
    const bool enableLOD = settings.lodMode != LODMode::Disabled &&
        std::isfinite(settings.minProjectedRadius) &&
        settings.minProjectedRadius > 0.0f;
    const bool enableOpacity = settings.enableOpacityFiltering &&
        std::isfinite(settings.minOpacity) &&
        settings.minOpacity > 0.0f;
    if (!enableFrustum && !enableLOD && !enableOpacity)
    {
        // Bypass filtering when all optimizations are disabled
        visibleIndices.resize(gaussians.size());
        std::iota(visibleIndices.begin(), visibleIndices.end(), uint32_t{ 0 });
    }
    else
    {
        if (enableFrustum)
        {
            frustum.update(viewProjection);
        }
        for (size_t i = 0; i < gaussians.size(); i++)
        {
            const GaussianBounds& gaussian = gaussians[i];
            // Frustum culling
            if (enableFrustum && !isVisible(gaussian, settings))
            {
                stats.frustumCulled++;
                continue;
            }
            // Opacity filtering
            if (enableOpacity && std::isfinite(gaussian.opacity) &&
                gaussian.opacity < settings.minOpacity)
            {
                stats.opacityCulled++;
                continue;
            }
            // Projected-size LOD
            if (enableLOD && !passesLOD(gaussian, settings))
            {
                stats.lodCulled++;
                continue;
            }
            visibleIndices.push_back(static_cast<uint32_t>(i));
        }
    }
    // Update visibility statistics
    stats.totalGaussians = gaussians.size();
    stats.visibleGaussians = visibleIndices.size();
    stats.culledGaussians = stats.totalGaussians - stats.visibleGaussians;
    if (stats.totalGaussians > 0)
    {
        stats.cullingPercentage = 100.0 * stats.culledGaussians / stats.totalGaussians;
    }
    auto end = std::chrono::steady_clock::now();
    stats.milliseconds = std::chrono::duration<double, std::milli>(end - start).count();
}

bool GaussianVisibility::isVisible(const GaussianBounds& gaussian, const VisibilitySettings& settings) const
{
    switch (settings.cullingMode)
    {
    case CullingMode::Disabled:
        return true;
    case CullingMode::Point:
        return frustum.containsPoint(gaussian.position);
    case CullingMode::Sphere:
        return frustum.intersectsSphere(gaussian.position, gaussian.sphereRadius * settings.cutoff);
    case CullingMode::AABB:
        return frustum.intersectsAABB(gaussian.position, gaussian.aabbHalfExtents * settings.cutoff);
    case CullingMode::Ellipsoid:
        return frustum.intersectsEllipsoid(gaussian.position, gaussian.covariance, settings.cutoff);
    case CullingMode::Hybrid:
        return frustum.intersectsHybrid(gaussian.position, gaussian.sphereRadius * settings.cutoff, gaussian.covariance, settings.cutoff);
    default:
        return true;
    }
}

bool GaussianVisibility::passesLOD(const GaussianBounds& gaussian, const VisibilitySettings& settings) const
{
    float sphereRadius = gaussian.sphereRadius * settings.cutoff;
    switch (settings.lodMode)
    {
    case LODMode::Disabled:
        return true;
    case LODMode::Sphere:
        return screenSpace.estimateSphereRadius(gaussian.position, sphereRadius) >= settings.minProjectedRadius;
    case LODMode::Ellipsoid:
        return screenSpace.estimateEllipsoidRadius(gaussian.position, sphereRadius, gaussian.covariance, settings.cutoff) >= settings.minProjectedRadius;
    default:
        return true;
    }
}


const std::vector<uint32_t>& GaussianVisibility::getVisibleIndices() const
{
    return visibleIndices;
}

const VisibilityStats& GaussianVisibility::getStats() const
{
    return stats;
}