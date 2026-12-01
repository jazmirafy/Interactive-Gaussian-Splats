#include "RenderBenchmark.h"
#include "GaussianVisibility.h"
#include "gaussian/Gaussian.hpp"
#include "render/GaussianRenderer.hpp"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

namespace
{
    struct BenchmarkConfig
    {
        const char* name;
        CullingMode cullingMode;
        LODMode lodMode;
        bool opacityFiltering;
        bool bypassVisibility = false;
    };

    struct BenchmarkResult
    {
        size_t totalGaussians = 0;
        size_t visibleGaussians = 0;

        double cullingPercentage = 0.0;
        double visibilityMs = 0.0;
        double rendererMs = 0.0;
        double frameMs = 0.0;
        double fps = 0.0;
    };

    BenchmarkResult benchmarkRendering(
        GLFWwindow* window,
        render::GaussianRenderer& renderer,
        const std::vector<GaussianBounds>& bounds,
        const BenchmarkConfig& config,
        const glm::mat4& view,
        const glm::mat4& projection,
        int viewportWidth,
        int viewportHeight,
        float nearPlane,
        int warmupFrames = 5,
        int measuredFrames = 30)
    {
        using Clock = std::chrono::steady_clock;

        GaussianVisibility visibility;
        VisibilitySettings settings;

        settings.cullingMode = config.cullingMode;
        settings.lodMode = config.lodMode;
        settings.enableOpacityFiltering = config.opacityFiltering;

        settings.cutoff = 3.0f;
        settings.minProjectedRadius = 0.5f;
        settings.minOpacity = 0.01f;

        renderer.setDrawOrder(config.bypassVisibility
            ? nullptr
            : &visibility.getVisibleIndices());

        BenchmarkResult result;
        result.totalGaussians = bounds.size();

        int completedFrames = 0;

        for (int frame = 0; frame < warmupFrames + measuredFrames; frame++)
        {
            glfwPollEvents();

            if (glfwWindowShouldClose(window)) break;

            // Ensure previous GPU work has completed
            glFinish();

            auto frameStart = Clock::now();

            if (!config.bypassVisibility)
            {
                visibility.update(
                    bounds,
                    view,
                    projection,
                    viewportWidth,
                    viewportHeight,
                    nearPlane,
                    settings
                );
            }

            auto visibilityEnd = Clock::now();

            glViewport(0, 0, viewportWidth, viewportHeight);
            glClearColor(0.025f, 0.03f, 0.05f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            auto rendererStart = Clock::now();

            renderer.draw(view, projection);

            auto rendererEnd = Clock::now();

            // Wait for GPU rendering to complete
            glFinish();

            auto frameEnd = Clock::now();

            glfwSwapBuffers(window);

            if (frame < warmupFrames) continue;

            if (!config.bypassVisibility)
            {
                result.visibilityMs += std::chrono::duration<double, std::milli>(
                    visibilityEnd - frameStart
                ).count();
            }

            result.rendererMs += std::chrono::duration<double, std::milli>(
                rendererEnd - rendererStart
            ).count();

            result.frameMs += std::chrono::duration<double, std::milli>(
                frameEnd - frameStart
            ).count();

            completedFrames++;
        }

        // Clear the pointer before the local visibility object is destroyed
        renderer.setDrawOrder(nullptr);

        if (completedFrames == 0)
        {
            return result;
        }

        result.visibilityMs /= completedFrames;
        result.rendererMs /= completedFrames;
        result.frameMs /= completedFrames;

        result.visibleGaussians = config.bypassVisibility
            ? bounds.size()
            : visibility.getStats().visibleGaussians;

        if (result.totalGaussians > 0)
        {
            result.cullingPercentage = 100.0 *
                (result.totalGaussians - result.visibleGaussians) /
                result.totalGaussians;
        }

        result.fps = result.frameMs > 0.0
            ? 1000.0 / result.frameMs
            : 0.0;

        return result;
    }
}

gaussian::GaussianSet makeBenchmarkGaussians(size_t count)
{
    gaussian::GaussianSet result;
    result.values.reserve(count);

    std::mt19937 generator(42);

    std::uniform_real_distribution<float> position(-50.0f, 50.0f);
    std::uniform_real_distribution<float> depth(2.0f, 80.0f);

    std::uniform_real_distribution<float> smallScale(0.002f, 0.02f);
    std::uniform_real_distribution<float> normalScale(0.02f, 0.08f);
    std::uniform_real_distribution<float> largeScale(0.3f, 1.0f);

    std::uniform_real_distribution<float> rotation(0.0f, 360.0f);
    std::uniform_real_distribution<float> color(0.1f, 1.0f);
    std::uniform_real_distribution<float> opacity(0.1f, 1.0f);
    std::uniform_real_distribution<float> probability(0.0f, 1.0f);

    for (size_t i = 0; i < count; i++)
    {
        gaussian::Gaussian value;

        value.position = glm::vec3(
            position(generator),
            position(generator),
            -depth(generator)
        );

        // Generate a mixture of Gaussian shapes
        switch (i % 4)
        {
        case 0:
            value.scale = glm::vec3(smallScale(generator));
            break;

        case 1:
            value.scale = glm::vec3(normalScale(generator));
            break;

        case 2:
            value.scale = glm::vec3(
                largeScale(generator),
                smallScale(generator),
                smallScale(generator)
            );
            break;

        case 3:
            value.scale = glm::vec3(
                smallScale(generator),
                largeScale(generator),
                smallScale(generator)
            );

            value.rotation = glm::quat(glm::radians(glm::vec3(
                rotation(generator),
                rotation(generator),
                rotation(generator)
            )));
            break;
        }

        value.color = glm::vec3(
            color(generator),
            color(generator),
            color(generator)
        );

        // Approximately 10% of Gaussians have very low opacity
        value.opacity = probability(generator) < 0.1f
            ? 0.005f
            : opacity(generator);

        result.values.push_back(value);
    }

    return result;
}

std::vector<GaussianBounds> makeBenchmarkBounds(const gaussian::GaussianSet& data)
{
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

    return bounds;
}

void printBenchmarkResult(
    std::ostream& output,
    const BenchmarkConfig& config,
    const BenchmarkResult& result,
    double baselineMs)
{
    double speedup = result.frameMs > 0.0
        ? baselineMs / result.frameMs
        : 0.0;

    output << std::fixed << std::setprecision(4)
        << result.totalGaussians << ","
        << config.name << ","
        << result.visibleGaussians << ","
        << result.cullingPercentage << ","
        << result.visibilityMs << ","
        << result.rendererMs << ","
        << result.frameMs << ","
        << result.fps << ","
        << speedup << '\n';
}

void runRenderBenchmarks(GLFWwindow* window, render::GaussianRenderer& renderer)
{
    // Disable VSync
    glfwSwapInterval(0);

    constexpr float nearPlane = 0.01f;
    constexpr float farPlane = 100.0f;

    const size_t datasetSizes[] = {
        10000,
        100000,
        1000000
    };

    const BenchmarkConfig configurations[] = {
        { "Baseline",      CullingMode::Disabled,  LODMode::Disabled,  false, true },
        { "Sphere",        CullingMode::Sphere,    LODMode::Disabled,  false },
        { "AABB",          CullingMode::AABB,      LODMode::Disabled,  false },
        { "Ellipsoid",     CullingMode::Ellipsoid, LODMode::Disabled,  false },
        { "Hybrid",        CullingMode::Hybrid,    LODMode::Disabled,  false },
        { "Sphere LOD",    CullingMode::Disabled,  LODMode::Sphere,    false },
        { "Ellipsoid LOD", CullingMode::Disabled,  LODMode::Ellipsoid, false },
        { "Opacity",       CullingMode::Disabled,  LODMode::Disabled,  true },
        { "Hybrid + LOD",  CullingMode::Hybrid,    LODMode::Ellipsoid, false },
        { "Combined",      CullingMode::Hybrid,    LODMode::Ellipsoid, true }
    };

    int viewportWidth, viewportHeight;
    glfwGetFramebufferSize(window, &viewportWidth, &viewportHeight);

    if (viewportWidth <= 0 || viewportHeight <= 0)
    {
        throw std::runtime_error("Invalid benchmark viewport.");
    }

    // Fixed camera for consistent comparisons
    const glm::mat4 view = glm::lookAt(
        glm::vec3(0.0f, 0.0f, 2.2f),
        glm::vec3(0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    const glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),
        static_cast<float>(viewportWidth) / viewportHeight,
        nearPlane,
        farPlane
    );

    const char* header =
        "Total,Configuration,Visible,CulledPercent,"
        "VisibilityMs,RendererMs,FrameMs,EffectiveFPS,Speedup";

    std::ofstream csv("RenderBenchmarkResults.csv");

    if (!csv)
    {
        throw std::runtime_error("Could not create benchmark results file.");
    }

    csv << header << '\n';

    std::cout << "\nIntegrated Rendering Benchmarks\n";
    std::cout << "Viewport: " << viewportWidth
        << "x" << viewportHeight << '\n';

    // Benchmark each dataset size
    for (size_t count : datasetSizes)
    {
        if (glfwWindowShouldClose(window)) break;

        std::cout << "\nGenerating " << count << " Gaussians...\n";

        gaussian::GaussianSet data = makeBenchmarkGaussians(count);
        std::vector<GaussianBounds> bounds = makeBenchmarkBounds(data);

        renderer.setGaussians(&data);

        double baselineMs = 0.0;

        std::cout << header << '\n';

        // Benchmark each optimization configuration
        for (const BenchmarkConfig& config : configurations)
        {
            BenchmarkResult result = benchmarkRendering(
                window,
                renderer,
                bounds,
                config,
                view,
                projection,
                viewportWidth,
                viewportHeight,
                nearPlane
            );

            if (glfwWindowShouldClose(window)) break;

            if (config.bypassVisibility)
            {
                baselineMs = result.frameMs;
            }

            printBenchmarkResult(std::cout, config, result, baselineMs);
            printBenchmarkResult(csv, config, result, baselineMs);

            csv.flush();
        }

        // Clear pointers before scene data is destroyed
        renderer.setDrawOrder(nullptr);
        renderer.setGaussians(nullptr);
    }

    std::cout << "\nBenchmark finished or stopped.\n";
    std::cout << "Results saved to RenderBenchmarkResults.csv\n";
}