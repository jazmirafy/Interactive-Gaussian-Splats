#include "gaussian/Gaussian.hpp"

#include <glm/gtc/matrix_transform.hpp>

namespace gaussian
{
glm::mat3 covariance(const Gaussian& gaussian)
{
    const glm::mat3 rotation = glm::mat3_cast(glm::normalize(gaussian.rotation));
    const glm::mat3 scale(
        glm::vec3(gaussian.scale.x, 0.0f, 0.0f),
        glm::vec3(0.0f, gaussian.scale.y, 0.0f),
        glm::vec3(0.0f, 0.0f, gaussian.scale.z));
    return rotation * scale * glm::transpose(scale) * glm::transpose(rotation);
}
}
