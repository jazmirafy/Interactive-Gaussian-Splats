
#include <GLFW/glfw3.h>

#include <iostream>
#include <algorithm>

#include "Viewer/Viewer.h"




double lastMouseX = 0.0;
double lastMouseY = 0.0;
bool wasRotating = false;



CameraInput getCameraInput(GLFWwindow* window)
{

    CameraInput input;

    input.moveForward = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
    input.moveBackward = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
    input.moveLeft = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
    input.moveRight = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;
    input.moveUp = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
    input.moveDown = glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS;
    input.reset = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;

    double mouseX;
    double mouseY;

    glfwGetCursorPos(window, &mouseX, &mouseY);
    input.rotateCamera = glfwGetMouseButton( window, GLFW_MOUSE_BUTTON_RIGHT ) == GLFW_PRESS;

    if (input.rotateCamera && wasRotating)
    {
        input.mouseDeltaX = static_cast<float>(mouseX - lastMouseX);
        input.mouseDeltaY = static_cast<float>(mouseY - lastMouseY);
    }

    lastMouseX = mouseX;
    lastMouseY = mouseY;

    wasRotating = input.rotateCamera;

    return input;
}


int main()
{

    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }


    // COnfig...
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

    glfwWindowHint(GLFW_DEPTH_BITS, 24);



    // Create a window
    GLFWwindow* window = glfwCreateWindow(
        1280,
        720,
        "Interactive Gaussian Splats",
        nullptr,
        nullptr
    );

    if (!window)
    {
        std::cerr << "Failed to create window\n";

        glfwTerminate();

        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);


    // Set viewer...
    Viewer viewer;
    viewer.Initialize();
    double lastTime = glfwGetTime();



    while (!glfwWindowShouldClose(window))
    {


        glfwPollEvents();
        double currentTime = glfwGetTime();
        float deltaTime = static_cast<float>( currentTime - lastTime );

        lastTime = currentTime;
        deltaTime = std::min(deltaTime, 0.1f);


        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(window, true);
            break;
        }

        // Get input...
        CameraInput input = getCameraInput(window);

        // Update our viewer...
        viewer.Update(input, deltaTime);
        viewer.Render();

        glfwSwapBuffers(window);
    }


    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
﻿#include <iostream>
#include "gaussian/PlyLoader.hpp"
#include "render/GaussianRenderer.hpp"
#include "optimization/GaussianVisibility.h"
#include "optimization/RenderBenchmark.h"
#include "DepthSort/DepthSortingAndTransparency.h"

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

    std::vector<DSAT::Ellipsoid> toDsatEllipsoids(const gaussian::GaussianSet& gaussians)
    {
        std::vector<DSAT::Ellipsoid> result;
        result.reserve(gaussians.values.size());
        for (const gaussian::Gaussian& value : gaussians.values)
        {
            DSAT::Ellipsoid ellipsoid;
            ellipsoid.position = value.position;
            ellipsoid.radii = value.scale;
            ellipsoid.orientation = value.rotation;
            ellipsoid.albedo = value.color;
            ellipsoid.alpha = value.opacity;
            result.push_back(ellipsoid);
        }
        return result;
    }

    GLuint compileCompositingShader(GLenum type, const char* source)
    {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);
        return shader;
    }

    GLuint createCompositingQuadProgram()
    {
        const char* vertexSource = R"(
            #version 330 core
            layout(location = 0) in vec2 aPos;
            layout(location = 1) in vec2 aUv;
            out vec2 vUv;
            void main()
            {
                vUv = aUv;
                gl_Position = vec4(aPos, 0.0, 1.0);
            }
        )";

        const char* fragmentSource = R"(
            #version 330 core
            in vec2 vUv;
            out vec4 fragColor;
            uniform sampler2D uCompositedTex;
            void main()
            {
                vec3 color = texture(uCompositedTex, vec2(vUv.x, 1.0 - vUv.y)).rgb;
                fragColor = vec4(color, 1.0);
            }
        )";

        GLuint vs = compileCompositingShader(GL_VERTEX_SHADER, vertexSource);
        GLuint fs = compileCompositingShader(GL_FRAGMENT_SHADER, fragmentSource);
        GLuint program = glCreateProgram();
        glAttachShader(program, vs);
        glAttachShader(program, fs);
        glLinkProgram(program);
        glDeleteShader(vs);
        glDeleteShader(fs);
        return program;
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
    // Depth sorting and alpha compositing are handled via DSAT::sortProjectedEllipsoids and DSAT::compositeProjectedEllipsoids
    glDisable(GL_BLEND);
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
            // Convert Gaussians and initialize depth sorting and compositing state
            const std::vector<DSAT::Ellipsoid> dsatEllipsoids = toDsatEllipsoids(data);
            const DSAT::SortOrder sortOrder = DSAT::SortOrder::front_to_back;
            const glm::vec3 ambientVolumeColor(0.025f, 0.03f, 0.05f);

            const float quadVertices[] = {
                -1.0f,  1.0f,  0.0f, 1.0f,
                -1.0f, -1.0f,  0.0f, 0.0f,
                 1.0f, -1.0f,  1.0f, 0.0f,

                -1.0f,  1.0f,  0.0f, 1.0f,
                 1.0f, -1.0f,  1.0f, 0.0f,
                 1.0f,  1.0f,  1.0f, 1.0f
            };
            GLuint quadVao = 0, quadVbo = 0;
            glGenVertexArrays(1, &quadVao);
            glGenBuffers(1, &quadVbo);
            glBindVertexArray(quadVao);
            glBindBuffer(GL_ARRAY_BUFFER, quadVbo);
            glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void*>(0));
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void*>(2 * sizeof(float)));
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            glBindVertexArray(0);

            const GLuint compositingProgram = createCompositingQuadProgram();

            GLuint compositedTexture = 0;
            glGenTextures(1, &compositedTexture);
            glBindTexture(GL_TEXTURE_2D, compositedTexture);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glBindTexture(GL_TEXTURE_2D, 0);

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
            const float fovRadians = glm::radians(45.0f);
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
                    fovRadians,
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

                // Project, depth-sort, and composite ellipsoids
                DSAT::CameraView dsatCamera;
                dsatCamera.view = view;
                dsatCamera.view_width = viewportWidth;
                dsatCamera.view_height = viewportHeight;
                dsatCamera.vertical_fov_radians = fovRadians;
                dsatCamera.near = nearPlane;

                const auto& visibleIndices = visibility.getVisibleIndices();
                std::vector<DSAT::ProjectedEllipsoid> projectedEllipsoids;
                projectedEllipsoids.reserve(visibleIndices.empty() ? dsatEllipsoids.size() : visibleIndices.size());

                if (!visibleIndices.empty())
                {
                    for (int idx : visibleIndices)
                    {
                        if (idx >= 0 && static_cast<size_t>(idx) < dsatEllipsoids.size())
                        {
                            DSAT::ProjectedEllipsoid projected;
                            if (DSAT::projectEllipsoid(dsatEllipsoids[idx], dsatCamera, projected))
                            {
                                projectedEllipsoids.push_back(projected);
                            }
                        }
                    }
                }
                else
                {
                    for (const DSAT::Ellipsoid& ellipsoid : dsatEllipsoids)
                    {
                        DSAT::ProjectedEllipsoid projected;
                        if (DSAT::projectEllipsoid(ellipsoid, dsatCamera, projected))
                        {
                            projectedEllipsoids.push_back(projected);
                        }
                    }
                }

                DSAT::sortProjectedEllipsoids(projectedEllipsoids, sortOrder);
                const std::vector<glm::vec3> compositedPixels = DSAT::compositeProjectedEllipsoids(
                    projectedEllipsoids,
                    dsatCamera,
                    sortOrder,
                    ambientVolumeColor
                );

                glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                glBindTexture(GL_TEXTURE_2D, compositedTexture);
                glTexImage2D(
                    GL_TEXTURE_2D,
                    0,
                    GL_RGB32F,
                    viewportWidth,
                    viewportHeight,
                    0,
                    GL_RGB,
                    GL_FLOAT,
                    compositedPixels.data()
                );
                glBindTexture(GL_TEXTURE_2D, 0);

                glViewport(0, 0, viewportWidth, viewportHeight);
                glClearColor(0.025f, 0.03f, 0.05f, 1.0f);
                glClear(GL_COLOR_BUFFER_BIT);

                // Draw the DSAT composited frame instead of uncomposited renderer.draw(view, projection)
                glUseProgram(compositingProgram);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, compositedTexture);
                glUniform1i(glGetUniformLocation(compositingProgram, "uCompositedTex"), 0);
                glBindVertexArray(quadVao);
                glDrawArrays(GL_TRIANGLES, 0, 6);
                glBindVertexArray(0);
                glBindTexture(GL_TEXTURE_2D, 0);
                glUseProgram(0);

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
            glDeleteTextures(1, &compositedTexture);
            glDeleteProgram(compositingProgram);
            glDeleteBuffers(1, &quadVbo);
            glDeleteVertexArrays(1, &quadVao);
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