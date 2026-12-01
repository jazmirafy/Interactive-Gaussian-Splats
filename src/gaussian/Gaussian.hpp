#pragma once

#include <vector>

#include <glm/mat3x3.hpp>
#include <glm/vec3.hpp>
#include <glm/gtc/quaternion.hpp>

namespace gaussian
{
struct Gaussian
{
    glm::vec3 position{0.0f};
    glm::vec3 scale{0.01f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 color{1.0f};
    float opacity{1.0f};
};

struct GaussianSet
{
    std::vector<Gaussian> values;
};

glm::mat3 covariance(const Gaussian& gaussian);
}
