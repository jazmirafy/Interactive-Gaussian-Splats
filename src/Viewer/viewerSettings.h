
#pragma once

#include <glm/glm.hpp>


struct ViewerSettings
{
    // Gaussian appearance
    float opacityMultiplier = 1.0f;
    float opacityMin = 0.0f;
    float opacityMax = 2.0f;

    float scaleMultiplier = 1.0f;
    float scaleMin = 0.1f;
    float scaleMax = 3.0f;

};