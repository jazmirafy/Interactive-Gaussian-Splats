#include <iostream>
#include "gaussian/PlyLoader.hpp"
#include "render/GaussianRenderer.hpp"
#include "optimization/GaussianVisibility.h"
#include "optimization/RenderBenchmark.h"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#pragma region Test Data Generation
namespace
{
gaussian::GaussianSet makeDemoGaussians()
{
    gaussian::GaussianSet result;
    for (int z = 0; z < 8; ++z)
    {
        for (int x = 0; x < 12; ++x)
        {
            gaussian::Gaussian value;
            value.position = glm::vec3((static_cast<float>(x) - 5.5f) * 0.18f, (static_cast<float>(z) - 3.5f) * 0.18f, 0.0f);
            value.scale = glm::vec3(0.065f + 0.01f * static_cast<float>(z % 3), 0.035f, 0.02f);
            value.rotation = glm::angleAxis(glm::radians(static_cast<float>(x * 7)), glm::vec3(0.0f, 0.0f, 1.0f));
            value.color = glm::vec3(0.2f + 0.06f * static_cast<float>(x), 0.25f + 0.08f * static_cast<float>(z), 0.9f);
            value.opacity = 0.9f;
            result.values.push_back(value);
        }
    }
    return result;
}

gaussian::GaussianSet makeOptimizationDemoGaussians()
{
    gaussian::GaussianSet result;
    auto addGaussian = [&](glm::vec3 position, glm::vec3 scale, glm::vec3 color, float opacity, float rotation = 0.0f)
        {
            gaussian::Gaussian value;
            value.position = position;
            value.scale = scale;
            value.color = color;
            value.opacity = opacity;
            value.rotation = glm::angleAxis(glm::radians(rotation), glm::vec3(0.0f, 0.0f, 1.0f));
            result.values.push_back(value);
        };
    // Normal visible Gaussians (16)
    for (int y = 0; y < 4; y++)
    {
        for (int x = 0; x < 4; x++)
        {
            addGaussian(
                { (x - 1.5f) * 0.25f, 0.2f + y * 0.15f, 0.0f },
                { 0.065f, 0.035f, 0.02f },
                { 0.2f, 0.5f, 1.0f },
                0.9f,
                static_cast<float>(x * 15)
            );
        }
    }
    // Offscreen Gaussians (8)
    for (int i = 0; i < 4; i++)
    {
        addGaussian({ -4.0f, i * 0.2f, 0.0f }, glm::vec3(0.05f), { 1.0f, 0.2f, 0.2f }, 0.9f);
        addGaussian({ 4.0f, i * 0.2f, 0.0f }, glm::vec3(0.05f), { 1.0f, 0.2f, 0.2f }, 0.9f);
    }
    // Frustum boundary Gaussians (4)
    addGaussian({ -1.7f,  0.3f, 0.0f }, { 0.02f, 0.15f, 0.02f }, { 1.0f, 0.6f, 0.1f }, 0.9f);
    addGaussian({ 1.7f,  0.3f, 0.0f }, { 0.02f, 0.15f, 0.02f }, { 1.0f, 0.6f, 0.1f }, 0.9f);
    addGaussian({ -1.7f, -0.3f, 0.0f }, { 0.15f, 0.02f, 0.02f }, { 1.0f, 0.6f, 0.1f }, 0.9f);
    addGaussian({ 1.7f, -0.3f, 0.0f }, { 0.15f, 0.02f, 0.02f }, { 1.0f, 0.6f, 0.1f }, 0.9f);
    // Subpixel Gaussians (8)
    for (int i = 0; i < 8; i++)
    {
        addGaussian(
            { (i - 3.5f) * 0.2f, -0.2f, 0.0f },
            glm::vec3(0.0001f),
            { 0.2f, 1.0f, 0.4f },
            0.9f
        );
    }
    // Low-opacity Gaussians (8)
    for (int i = 0; i < 8; i++)
    {
        addGaussian(
            { (i - 3.5f) * 0.2f, -0.5f, 0.0f },
            glm::vec3(0.05f),
            { 0.7f, 0.3f, 1.0f },
            0.005f
        );
    }
    return result;
}
}
#pragma endregion

int main(int argc, char** argv)
{
    if (glfwInit() == GLFW_FALSE)
    {
        std::cerr << "glfw initialization failed\n";
        return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Interactive Gaussian Splats", nullptr, nullptr);
    if (window == nullptr)
    {
        std::cerr << "window creation failed\n";
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwMakeContextCurrent(window);

    if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) == 0)
    {
        std::cerr << "glad initialization failed\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    std::cout << "opengl renderer " << reinterpret_cast<const char*>(glGetString(GL_RENDERER)) << '\n';
    std::cout << "opengl version " << reinterpret_cast<const char*>(glGetString(GL_VERSION)) << '\n';
    // Enable back-to-front alpha compositing
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    try
    {
        render::GaussianRenderer renderer;
        renderer.initialize(std::filesystem::path(IGS_SHADER_DIR));
        if (argc > 1 && std::string(argv[1]) == "--benchmark")
        {
            runRenderBenchmarks(window, renderer);
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        else
        {
            gaussian::GaussianSet data;
            if (argc > 1 && std::string(argv[1]) == "--optimization-demo")
            {
                data = makeOptimizationDemoGaussians();
                std::cout << "using optimization demo gaussians " << data.values.size() << '\n';
            }
            else if (argc > 1)
            {
                gaussian::PlyLoadResult loaded = gaussian::PlyLoader().load(argv[1]);
                data = std::move(loaded.data);
                for (const std::string& warning : loaded.warnings)
                {
                    std::cerr << "ply warning " << warning << '\n';
                }
                std::cout << "loaded gaussians " << data.values.size() << '\n';
            }
            else
            {
                data = makeDemoGaussians();
                std::cout << "using demo gaussians " << data.values.size() << '\n';
            }

            renderer.setGaussians(&data);
            // Precompute visibility bounds for all Gaussians
            std::vector<GaussianBounds> bounds;
            bounds.reserve(data.values.size());

            for (const gaussian::Gaussian& value : data.values)
            {
                bounds.push_back(GaussianBounds::create(
                    value.position,
                    value.scale,
                    gaussian::covariance(value),
                    value.opacity
                ));
            }
            // Initialize visibility and optimization settings
            GaussianVisibility visibility;
            VisibilitySettings visibilitySettings;
            //visibilitySettings.cullingMode = CullingMode::Sphere;
            //visibilitySettings.cutoff = 3.0f;
            //visibilitySettings.lodMode = LODMode::Disabled;
            //visibilitySettings.minProjectedRadius = 0.5f;
            //visibilitySettings.enableOpacityFiltering = false;
            //visibilitySettings.minOpacity = 0.01f;

            //visibilitySettings.cullingMode = CullingMode::Hybrid;
            //visibilitySettings.cutoff = 3.0f;
            //visibilitySettings.lodMode = LODMode::Ellipsoid;
            //visibilitySettings.minProjectedRadius = 0.5f;
            //visibilitySettings.enableOpacityFiltering = true;
            //visibilitySettings.minOpacity = 0.01f;

            // Supply the visible-index collection to the renderer
            renderer.setDrawOrder(&visibility.getVisibleIndices());

            const float nearPlane = 0.01f;
            const float farPlane = 100.0f;
            const glm::mat4 view = glm::lookAt(
                glm::vec3(0.0f, 0.0f, 2.2f),
                glm::vec3(0.0f),
                glm::vec3(0.0f, 1.0f, 0.0f)
            );

            double lastStatsTime = glfwGetTime();

            while (glfwWindowShouldClose(window) == GLFW_FALSE)
            {
                glfwPollEvents();

                int viewportWidth, viewportHeight;
                glfwGetFramebufferSize(window, &viewportWidth, &viewportHeight);

                if (viewportWidth <= 0 || viewportHeight <= 0) continue;

                const glm::mat4 projection = glm::perspective(
                    glm::radians(45.0f),
                    static_cast<float>(viewportWidth) / viewportHeight,
                    nearPlane,
                    farPlane
                );

                // Update visibility before rendering
                visibility.update(
                    bounds,
                    view,
                    projection,
                    viewportWidth,
                    viewportHeight,
                    nearPlane,
                    visibilitySettings
                );

                glViewport(0, 0, viewportWidth, viewportHeight);
                glClearColor(0.025f, 0.03f, 0.05f, 1.0f);
                glClear(GL_COLOR_BUFFER_BIT);

                renderer.draw(view, projection);

                glfwSwapBuffers(window);

                // Report visibility statistics once per second
                double currentTime = glfwGetTime();

                if (currentTime - lastStatsTime >= 1.0)
                {
                    const VisibilityStats& stats = visibility.getStats();

                    std::cout
                        << "Visible: " << stats.visibleGaussians
                        << "/" << stats.totalGaussians
                        << " | Frustum: " << stats.frustumCulled
                        << " | LOD: " << stats.lodCulled
                        << " | Opacity: " << stats.opacityCulled
                        << " | Culled: " << stats.cullingPercentage << "%"
                        << " | Visibility: " << stats.milliseconds << " ms\n";

                    lastStatsTime = currentTime;
                }
            }
            renderer.setDrawOrder(nullptr);
            renderer.setGaussians(nullptr);
        }
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return EXIT_SUCCESS;
}
