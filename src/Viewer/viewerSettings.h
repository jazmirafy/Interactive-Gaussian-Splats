
#pragma once

#include <iostream>
#include <glm/glm.hpp>

#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>

#include <utility>
#include <algorithm>
#pragma comment(lib, "opengl32.lib")


struct ViewerSettings
{
    // Gaussian appearance
    float opacityMultiplier = 1.0f;
    float opacityMin = 0.0f;
    float opacityMax = 2.0f;

    float scaleMultiplier = 1.0f;
    float scaleMin = 0.1f;
    float scaleMax = 3.0f;


    void AddTo__OpacityMultiplier(float value)
    {

        // Set value and clamp...
        opacityMultiplier += value;
        opacityMultiplier = std::clamp(
            opacityMultiplier,
            opacityMin,
            opacityMax);

        // Write console message...
        std::cout << "Current Opacity: " << opacityMultiplier << "\n";
    }

    void AddTo__ScaleMultiplier(float value)
    {

        // Set value and clamp...
        scaleMultiplier += value;
        scaleMultiplier = std::clamp(
            scaleMultiplier,
            scaleMin,
            scaleMax);

        // Write console message...
        std::cout << "Current Scale: " << scaleMultiplier << "\n";
    }

};