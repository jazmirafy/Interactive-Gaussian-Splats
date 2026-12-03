#pragma once

#include "gaussian/Gaussian.hpp"
#include "render/ShaderProgram.hpp"
#include "Viewer/viewerSettings.h"

#include <cstdint>
#include <filesystem>
#include <vector>

#include <glm/mat4x4.hpp>

namespace render
{
struct RenderGaussian
{
    glm::vec2 centerNdc{0.0f};
    glm::vec2 axisNdcX{0.0f};
    glm::vec2 axisNdcY{0.0f};
    glm::vec3 color{1.0f};
    float opacity{1.0f};
};

class GaussianRenderer
{
public:
    GaussianRenderer() = default;
    ~GaussianRenderer();
    GaussianRenderer(const GaussianRenderer&) = delete;
    GaussianRenderer& operator=(const GaussianRenderer&) = delete;

    void initialize(const std::filesystem::path& shaderDirectory);
    void setGaussians(const gaussian::GaussianSet* gaussians);
    void setDrawOrder(const std::vector<std::uint32_t>* drawOrder);
    void draw(const glm::mat4& view, const glm::mat4& projection);

    void setMultipliers(const ViewerSettings& settings);

private:
    void createBuffers();
    void updateProjectedBuffer(const glm::mat4& view, const glm::mat4& projection);

    const gaussian::GaussianSet* gaussians_{nullptr};
    std::vector<glm::mat3> cachedCovariances_;
    const std::vector<std::uint32_t>* drawOrder_{nullptr};
    ShaderProgram shader_;
    GLuint vertexArray_{0};
    GLuint quadBuffer_{0};
    GLuint instanceBuffer_{0};
    std::size_t instanceCount_{0};

    float mult_Scale = 1.0f;
    float mult_Opacity = 1.0f;
};
}
