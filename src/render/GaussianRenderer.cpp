#include "render/GaussianRenderer.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>

#include <glm/geometric.hpp>

namespace
{
struct EigenResult
{
    float major;
    float minor;
    glm::vec2 direction;
};

EigenResult eigenvalues(const glm::mat2& covariance)
{
    const float a = covariance[0][0];
    const float b = covariance[1][0];
    const float d = covariance[1][1];
    const float discriminant = std::sqrt(std::max(0.0f, (a - d) * (a - d) + 4.0f * b * b));
    const float major = std::max(1.0e-12f, 0.5f * (a + d + discriminant));
    const float minor = std::max(1.0e-12f, 0.5f * (a + d - discriminant));
    glm::vec2 direction;
    if (std::abs(b) > 1.0e-8f)
    {
        direction = glm::normalize(glm::vec2(major - d, b));
    }
    else
    {
        direction = a >= d ? glm::vec2(1.0f, 0.0f) : glm::vec2(0.0f, 1.0f);
    }
    return {major, minor, direction};
}
}

namespace render
{
GaussianRenderer::~GaussianRenderer()
{
    if (instanceBuffer_ != 0) glDeleteBuffers(1, &instanceBuffer_);
    if (quadBuffer_ != 0) glDeleteBuffers(1, &quadBuffer_);
    if (vertexArray_ != 0) glDeleteVertexArrays(1, &vertexArray_);
}

void GaussianRenderer::initialize(const std::filesystem::path& shaderDirectory)
{
    shader_.load(shaderDirectory / "gaussian.vert", shaderDirectory / "gaussian.frag");
    createBuffers();
}

void GaussianRenderer::setGaussians(const gaussian::GaussianSet* gaussians)
{
    gaussians_ = gaussians;
    // Precompute world-space covariance matrices
    cachedCovariances_.clear();
    if (gaussians_ == nullptr)
        return;
    cachedCovariances_.reserve(gaussians_->values.size());
    for (const auto& value : gaussians_->values)
    {
        cachedCovariances_.push_back(gaussian::covariance(value));
    }
}

void GaussianRenderer::setDrawOrder(const std::vector<std::uint32_t>* drawOrder)
{
    drawOrder_ = drawOrder;
}

void GaussianRenderer::setMultipliers(const ViewerSettings& settings)
{
    mult_Opacity = settings.opacityMultiplier;
    mult_Scale = settings.scaleMultiplier;
}


void GaussianRenderer::createBuffers()
{
    constexpr float quad[] = {-1.0f, -1.0f, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f};
    glGenVertexArrays(1, &vertexArray_);
    glGenBuffers(1, &quadBuffer_);
    glGenBuffers(1, &instanceBuffer_);
    glBindVertexArray(vertexArray_);
    glBindBuffer(GL_ARRAY_BUFFER, quadBuffer_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glBindBuffer(GL_ARRAY_BUFFER, instanceBuffer_);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_STREAM_DRAW);
    constexpr GLsizei stride = sizeof(RenderGaussian);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(RenderGaussian, centerNdc)));
    glVertexAttribDivisor(1, 1);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(RenderGaussian, axisNdcX)));
    glVertexAttribDivisor(2, 1);
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(RenderGaussian, axisNdcY)));
    glVertexAttribDivisor(3, 1);
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(RenderGaussian, color)));
    glVertexAttribDivisor(4, 1);
    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5, 1, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(RenderGaussian, opacity)));
    glVertexAttribDivisor(5, 1);
    glBindVertexArray(0);
}

void GaussianRenderer::updateProjectedBuffer(const glm::mat4& view, const glm::mat4& projection)
{
    std::vector<RenderGaussian> projected;
    if (gaussians_ == nullptr)
    {
        instanceCount_ = 0;
        return;
    }
    const bool useExternalOrder = drawOrder_ != nullptr;
    const std::size_t count = useExternalOrder ? drawOrder_->size() : gaussians_->values.size();
    projected.reserve(count);
    const glm::mat3 viewLinear(view);
    const float focalX = projection[0][0];
    const float focalY = projection[1][1];
    for (std::size_t orderIndex = 0; orderIndex < count; ++orderIndex)
    {
        const std::size_t index = useExternalOrder ? (*drawOrder_)[orderIndex] : orderIndex;
        if (index >= gaussians_->values.size()) continue;
        const gaussian::Gaussian& value = gaussians_->values[index];
        const glm::vec3 cameraPosition = glm::vec3(view * glm::vec4(value.position, 1.0f));
        const float depth = -cameraPosition.z;
        if (depth <= 1.0e-4f) continue;
        const glm::mat3 cameraCovariance = viewLinear * cachedCovariances_[index] * glm::transpose(viewLinear);
        const float inverseDepth = 1.0f / depth;
        const float inverseDepthSquared = inverseDepth * inverseDepth;
        const glm::vec3 jacobianX(focalX * inverseDepth, 0.0f, focalX * cameraPosition.x * inverseDepthSquared);
        const glm::vec3 jacobianY(0.0f, focalY * inverseDepth, focalY * cameraPosition.y * inverseDepthSquared);
        const glm::vec3 transformedX = cameraCovariance * jacobianX;
        const glm::vec3 transformedY = cameraCovariance * jacobianY;
        const glm::mat2 screenCovariance(
            glm::vec2(glm::dot(jacobianX, transformedX), glm::dot(jacobianY, transformedX)),
            glm::vec2(glm::dot(jacobianX, transformedY), glm::dot(jacobianY, transformedY)));
        const EigenResult eigen = eigenvalues(screenCovariance);
        const glm::vec2 perpendicular(-eigen.direction.y, eigen.direction.x);
        const glm::vec4 clip = projection * view * glm::vec4(value.position, 1.0f);
        if (clip.w <= 0.0f) continue;

        const glm::vec2 len_majorAxis = eigen.direction * (3.0f * std::sqrt(eigen.major) * mult_Scale);
        const glm::vec2 len_minorAxis = perpendicular * (3.0f * std::sqrt(eigen.minor) * mult_Scale);
        const float opacity = std::clamp(value.opacity * mult_Opacity, 0.0f, 1.0f);

        projected.push_back({
            glm::vec2(clip.x, clip.y) / clip.w,
            len_majorAxis,
            len_minorAxis,
            value.color,
            opacity});


    }
    instanceCount_ = projected.size();
    glBindBuffer(GL_ARRAY_BUFFER, instanceBuffer_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(projected.size() * sizeof(RenderGaussian)), projected.data(), GL_STREAM_DRAW);
}

void GaussianRenderer::draw(const glm::mat4& view, const glm::mat4& projection)
{
    updateProjectedBuffer(view, projection);
    shader_.use();
    glBindVertexArray(vertexArray_);
    glDrawArraysInstanced(GL_TRIANGLE_FAN, 0, 4, static_cast<GLsizei>(instanceCount_));
    glBindVertexArray(0);
}
}
