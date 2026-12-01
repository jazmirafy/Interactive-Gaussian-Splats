#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
#include <glm/glm.hpp>

#include "Frustum.h"
#include "ScreenSpace.h"

enum class CullingMode { Disabled, Point, Sphere, AABB, Ellipsoid, Hybrid };
enum class LODMode { Disabled, Sphere, Ellipsoid };

struct GaussianBounds
{
    glm::vec3 position;
    float sphereRadius;
    glm::vec3 aabbHalfExtents;
    glm::mat3 covariance;
    float opacity = 1.0f;
    // Generate unscaled bounds from activated Gaussian data
    static GaussianBounds create(const glm::vec3& position, const glm::vec3& scale, const glm::mat3& covariance, float opacity = 1.0f);
};

struct VisibilitySettings
{
    CullingMode cullingMode = CullingMode::Sphere;
    float cutoff = 3.0f;
    LODMode lodMode = LODMode::Disabled;
    float minProjectedRadius = 0.5f;
    bool enableOpacityFiltering = false;
    float minOpacity = 0.01f;
};

struct VisibilityStats
{
    size_t totalGaussians = 0;
    size_t visibleGaussians = 0;
    size_t culledGaussians = 0;
    size_t frustumCulled = 0;
    size_t opacityCulled = 0;
    size_t lodCulled = 0;
    double cullingPercentage = 0.0;
    double milliseconds = 0.0;
};

class GaussianVisibility
{
public:
    // Visibility filtering without screen-space LOD
    void update(std::span<const GaussianBounds> gaussians, const glm::mat4& viewProjection, const VisibilitySettings& settings);
    // Complete visibility pipeline with screen-space LOD
    void update(std::span<const GaussianBounds> gaussians, const glm::mat4& view, const glm::mat4& projection, int viewportWidth, int viewportHeight, float nearPlane, const VisibilitySettings& settings);
    // Indices refer to the original Gaussian collection
    const std::vector<uint32_t>& getVisibleIndices() const;
    const VisibilityStats& getStats() const;

private:
    Frustum frustum;
    ScreenSpace screenSpace;

    std::vector<uint32_t> visibleIndices;
    VisibilityStats stats;

    void filterGaussians(std::span<const GaussianBounds> gaussians, const glm::mat4& viewProjection, const VisibilitySettings& settings);
    bool isVisible(const GaussianBounds& gaussian, const VisibilitySettings& settings) const;
    bool passesLOD(const GaussianBounds& gaussian, const VisibilitySettings& settings) const;
};