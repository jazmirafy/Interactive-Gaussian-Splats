
#pragma once

#include <glm/glm.hpp>


struct ViewerSettings
{
    // Gaussian appearance
    float opacityMultiplier = 1.0f;
    float scaleMultiplier = 1.0f;

    // Scene appearance
    glm::vec3 backgroundColor{ 0.0f };
};