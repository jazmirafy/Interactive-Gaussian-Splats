#include "gaussian/PlyLoader.hpp"
#include "render/GaussianRenderer.hpp"
#include "Camera/cameraController.h"
#include "optimization/GaussianVisibility.h"
#include "Viewer/viewerSettings.h"
#include "Viewer/viewer.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <limits>
#include <string>
#include <utility>
#include <vector>
#include <iomanip>

namespace
{
std::vector<std::string> droppedPaths;
float pendingScroll = 0.0f;

void onMouseWheel(GLFWwindow*, double, double yOffset)
{
    pendingScroll += static_cast<float>(yOffset);
}

void onFilesDropped(GLFWwindow*, int count, const char** paths)
{
    for (int i = 0; i < count; ++i) droppedPaths.emplace_back(paths[i]);
}

gaussian::GaussianSet makeDemoGaussians()
{
    gaussian::GaussianSet result;
    for (int z = 0; z < 8; ++z)
    {
        for (int x = 0; x < 12; ++x)
        {
            gaussian::Gaussian value;
            value.position = {(static_cast<float>(x) - 5.5f) * 0.18f,
                              (static_cast<float>(z) - 3.5f) * 0.18f, 0.0f};
            value.scale = {0.065f + 0.01f * static_cast<float>(z % 3), 0.035f, 0.02f};
            value.rotation = glm::angleAxis(glm::radians(static_cast<float>(x * 7)), glm::vec3(0, 0, 1));
            value.color = {0.2f + 0.06f * static_cast<float>(x), 0.25f + 0.08f * static_cast<float>(z), 0.9f};
            value.opacity = 0.9f;
            result.values.push_back(value);
        }
    }
    return result;
}

std::vector<GaussianBounds> buildGaussianBounds(
    const gaussian::GaussianSet& data)
{
    std::vector<GaussianBounds> bounds;
    bounds.reserve(data.values.size());
    for (const auto& value : data.values)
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

struct SceneFrame
{
    float radius{1.0f};
    float floorY{-1.0f};
};

SceneFrame frameScene(gaussian::GaussianSet& data, Camera& camera, bool flipUpsideDown = false)
{
    if (data.values.empty()) return {};
    if (flipUpsideDown)
    {
        const glm::quat flip = glm::angleAxis(glm::pi<float>(), glm::vec3(1.0f, 0.0f, 0.0f));
        for (auto& gaussian : data.values)
        {
            gaussian.position = glm::vec3(gaussian.position.x, -gaussian.position.y, -gaussian.position.z);
            gaussian.rotation = glm::normalize(flip * gaussian.rotation);
        }
    }
    glm::vec3 minimum(std::numeric_limits<float>::max());
    glm::vec3 maximum(std::numeric_limits<float>::lowest());
    for (const auto& gaussian : data.values)
    {
        minimum = glm::min(minimum, gaussian.position);
        maximum = glm::max(maximum, gaussian.position);
    }
    const glm::vec3 center = (minimum + maximum) * 0.5f;
    const float radius = std::max(0.1f, glm::length(maximum - minimum) * 0.5f);
    for (auto& gaussian : data.values) gaussian.position -= center;
    camera.Reset();
    camera.SetFOV(50.0f);
    camera.SetClipPlanes(std::max(0.001f, radius / 10000.0f), radius * 100.0f + 1.0f);
    const float distance = radius / std::tan(glm::radians(camera.GetFOV()) * 0.5f) * 1.35f;
    camera.Move({0.0f, 0.0f, distance});
    camera.SetOrbitTarget(glm::vec3(0.0f));
    camera.SetOrbitMode(true);
    return {radius, minimum.y - center.y - radius * 0.04f};
}

std::vector<glm::vec3> makeGrid(const SceneFrame& frame)
{
    const float spacing = std::max(frame.radius / 12.0f, 0.02f);
    const float extent = frame.radius * 3.0f;
    const int lines = static_cast<int>(std::ceil(extent / spacing));
    std::vector<glm::vec3> vertices;
    vertices.reserve(static_cast<std::size_t>((lines * 2 + 1) * 4));
    for (int i = -lines; i <= lines; ++i)
    {
        const float coordinate = static_cast<float>(i) * spacing;
        vertices.emplace_back(coordinate, frame.floorY, -extent);
        vertices.emplace_back(coordinate, frame.floorY, extent);
        vertices.emplace_back(-extent, frame.floorY, coordinate);
        vertices.emplace_back(extent, frame.floorY, coordinate);
    }
    return vertices;
}

bool hasPlyExtension(const std::filesystem::path& path)
{
    std::string extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return extension == ".ply";
}

std::filesystem::path startupPly(const char* executable)
{
    const std::vector<std::filesystem::path> candidates = {
        std::filesystem::absolute(executable).parent_path() / "assets" / "sample.ply",
        std::filesystem::path(IGS_ASSET_DIR) / "sample.ply",
        std::filesystem::current_path() / "assets" / "sample.ply"};
    for (const auto& candidate : candidates)
        if (std::filesystem::exists(candidate)) return candidate;
    return {};
}
}

int main(int argc, char** argv)
{
    if (glfwInit() == GLFW_FALSE)
    {
        std::cerr << "GLFW initialization failed\n";
        return EXIT_FAILURE;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Interactive Gaussian Splats", nullptr, nullptr);
    if (!window)
    {
        std::cerr << "Could not create the OpenGL 3.3 window\n";
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        std::cerr << "GLAD initialization failed\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwSetDropCallback(window, onFilesDropped);
    glfwSetScrollCallback(window, onMouseWheel);
    std::cout << "OpenGL " << reinterpret_cast<const char*>(glGetString(GL_VERSION))
              << " | " << reinterpret_cast<const char*>(glGetString(GL_RENDERER)) << '\n'
              << "Controls: left drag orbit, right drag pan, wheel zoom; WASD move, Shift faster, Alt slower, V orbit/fly, R reset. Drop a .ply to load it.\n";

    try
    {
        render::GaussianRenderer renderer;
        renderer.initialize(std::filesystem::path(IGS_SHADER_DIR));
        render::ShaderProgram gridShader;
        gridShader.load(std::filesystem::path(IGS_SHADER_DIR) / "grid.vert",
                        std::filesystem::path(IGS_SHADER_DIR) / "grid.frag");
        GLuint gridVao = 0, gridVbo = 0;
        glGenVertexArrays(1, &gridVao);
        glGenBuffers(1, &gridVbo);
        glBindVertexArray(gridVao);
        glBindBuffer(GL_ARRAY_BUFFER, gridVbo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
        glBindVertexArray(0);

        auto uploadGrid = [&](const SceneFrame& frame)
        {
            const std::vector<glm::vec3> vertices = makeGrid(frame);
            glBindBuffer(GL_ARRAY_BUFFER, gridVbo);
            glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(glm::vec3)), vertices.data(), GL_STATIC_DRAW);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            return static_cast<GLsizei>(vertices.size());
        };
        gaussian::GaussianSet data;
        Camera camera;
        SceneFrame sceneFrame;
        GLsizei gridVertexCount = 0;
        std::filesystem::path initialPath;
        if (argc > 1 && hasPlyExtension(argv[1])) initialPath = argv[1];
        else initialPath = startupPly(argv[0]);

        if (!initialPath.empty())
        {
            try
            {
                data = gaussian::PlyLoader().load(initialPath).data;
                sceneFrame = frameScene(data, camera, true);
                gridVertexCount = uploadGrid(sceneFrame);
                std::cout << "Loaded " << data.values.size() << " Gaussians from " << initialPath.string() << '\n';
            }
            catch (const std::exception& error)
            {
                std::cerr << "Could not load startup PLY: " << error.what() << '\n';
            }
        }
        else
        {
            std::cerr << "assets/sample.ply was not found; showing the built-in demo scene.\n";
        }
        if (data.values.empty())
        {
            data = makeDemoGaussians();
            sceneFrame = frameScene(data, camera);
            gridVertexCount = uploadGrid(sceneFrame);
            std::cout << "Showing built-in demo scene (" << data.values.size() << " Gaussians).\n";
        }

        renderer.setGaussians(&data);
        std::vector<GaussianBounds> gaussianBounds =
            buildGaussianBounds(data);
        GaussianVisibility visibility;
        VisibilitySettings visibilitySettings;
        visibilitySettings.cullingMode = CullingMode::Sphere;
        visibilitySettings.cutoff = 3.0f;
        visibilitySettings.lodMode = LODMode::Sphere;
        visibilitySettings.minProjectedRadius = 0.5f;
        visibilitySettings.enableOpacityFiltering = true;
        visibilitySettings.minOpacity = 0.01f;

        std::vector<std::uint32_t> drawOrder;
        std::vector<float> depthKeys;
        renderer.setDrawOrder(&drawOrder);

        CameraController cameraController;
        cameraController.movementSpeed = sceneFrame.radius * 2.0f;
        double previousMouseX = 0.0, previousMouseY = 0.0;
        bool wasDragging = false;
        bool wasToggleDown = false;
        double previousTime = glfwGetTime();
        // Performance tracking
        double fpsUpdateTime = glfwGetTime();
        int frameCount = 0;
        double averageFPS = 0.0;
        double averageFrameTime = 0.0;

        std::string sceneName = initialPath.empty()
            ? "Demo Scene"
            : initialPath.filename().string();

        ViewerSettings viewerSettings;


        while (!glfwWindowShouldClose(window))
        {
            glfwPollEvents();
            while (!droppedPaths.empty())
            {
                const std::filesystem::path path = droppedPaths.back();
                droppedPaths.clear();
                if (!hasPlyExtension(path))
                {
                    std::cerr << "Dropped file is not a .ply file: " << path.string() << '\n';
                    glfwSetWindowTitle(window, "Interactive Gaussian Splats - drop a .ply file");
                    continue;
                }
                try
                {
                    gaussian::GaussianSet replacement = gaussian::PlyLoader().load(path).data;
                    if (replacement.values.empty()) throw std::runtime_error("PLY contains no Gaussian vertices");
                    sceneFrame = frameScene(replacement, camera);
                    data = std::move(replacement);
                    renderer.setGaussians(&data);
                    gaussianBounds = buildGaussianBounds(data);
                    gridVertexCount = uploadGrid(sceneFrame);
                    cameraController.movementSpeed = sceneFrame.radius * 2.0f;
                    drawOrder.clear();
                    glfwSetWindowTitle(window, ("Interactive Gaussian Splats - " + path.filename().string()).c_str());
                    std::cout << "Loaded " << data.values.size() << " Gaussians from " << path.string() << '\n';
                    // Update performance tracking
                    sceneName = path.filename().string();
                    frameCount = 0;
                    fpsUpdateTime = glfwGetTime();
                }
                catch (const std::exception& error)
                {
                    std::cerr << "Could not load dropped PLY " << path.string() << ": " << error.what() << '\n';
                    glfwSetWindowTitle(window, "Interactive Gaussian Splats - PLY load failed (see console)");
                }
            }

            const double now = glfwGetTime();
            const float deltaTime = static_cast<float>(std::min(now - previousTime, 0.1));
            previousTime = now;

            // Update Gaussian Vars //
            Viewer::UpdateViewerSettings(window, viewerSettings, deltaTime);
            renderer.setMultipliers(viewerSettings);

            // Update Free Camera //
            CameraInput input;
            input.moveForward = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
            input.moveBackward = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
            input.moveLeft = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
            input.moveRight = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;
            input.moveUp = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
            input.moveDown = glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS;
            input.reset = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
            const bool leftDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
            const bool rightDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
            input.orbitDrag = leftDown;
            input.panDrag = rightDown;
            input.fastMove = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
            input.slowMove = glfwGetKey(window, GLFW_KEY_LEFT_ALT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT_ALT) == GLFW_PRESS;
            const bool toggleDown = glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS;
            input.toggleOrbit = toggleDown && !wasToggleDown;
            wasToggleDown = toggleDown;
            double mouseX = 0.0, mouseY = 0.0;
            glfwGetCursorPos(window, &mouseX, &mouseY);
            if ((leftDown || rightDown) && wasDragging)
            {
                input.mouseDeltaX = static_cast<float>(mouseX - previousMouseX);
                input.mouseDeltaY = static_cast<float>(mouseY - previousMouseY);
            }
            previousMouseX = mouseX;
            previousMouseY = mouseY;
            wasDragging = leftDown || rightDown;
            input.wheelDelta = pendingScroll;
            pendingScroll = 0.0f;
            if (input.reset)
            {
                sceneFrame = frameScene(data, camera);
                gaussianBounds = buildGaussianBounds(data);
                gridVertexCount = uploadGrid(sceneFrame);
            }
            else cameraController.Update(camera, input, deltaTime);



            int width = 0, height = 0;
            glfwGetFramebufferSize(window, &width, &height);
            if (width <= 0 || height <= 0) continue;
            camera.SetViewport(width, height);
            const glm::mat4 view = camera.GetViewMatrix();
            const glm::mat4 projection = camera.GetProjectionMatrix();

            visibility.update(gaussianBounds, view, projection, width, height, camera.GetNearPlane(), visibilitySettings);
            drawOrder = visibility.getVisibleIndices();
            // Precompute camera-space depths for visible Gaussians
            depthKeys.resize(data.values.size());
            for (const std::uint32_t index : drawOrder)
            {
                depthKeys[index] =
                    (view * glm::vec4(data.values[index].position, 1.0f)).z;
            }
            // Sort using precomputed depths
            std::sort(
                drawOrder.begin(),
                drawOrder.end(),
                [&depthKeys](std::uint32_t a, std::uint32_t b)
                {
                    return depthKeys[a] < depthKeys[b];
                }
            );

            glViewport(0, 0, width, height);
            glDisable(GL_DEPTH_TEST);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glClearColor(0.025f, 0.03f, 0.05f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            gridShader.use();
            const glm::mat4 viewProjection = projection * view;
            glUniformMatrix4fv(glGetUniformLocation(gridShader.id(), "viewProjection"), 1, GL_FALSE,
                               &viewProjection[0][0]);
            glBindVertexArray(gridVao);
            glDrawArrays(GL_LINES, 0, gridVertexCount);
            glBindVertexArray(0);
            renderer.draw(view, projection);
            glDisable(GL_BLEND);
            glfwSwapBuffers(window);

            // Update performance statistics
            ++frameCount;
            const double currentTime = glfwGetTime();
            const double elapsedTime = currentTime - fpsUpdateTime;
            if (elapsedTime >= 1.0)
            {
                averageFPS = frameCount / elapsedTime;
                averageFrameTime = (elapsedTime * 1000.0) / frameCount;

                const std::string title =
                    "Interactive Gaussian Splats - " + sceneName +
                    " | FPS: " + std::to_string(static_cast<int>(averageFPS)) +
                    " | Frame: " +
                    std::to_string(static_cast<int>(averageFrameTime)) + " ms" +
                    " | Visible: " +
                    std::to_string(visibility.getVisibleIndices().size()) +
                    "/" + std::to_string(data.values.size());
                glfwSetWindowTitle(window, title.c_str());
                std::cout << std::fixed << std::setprecision(2)
                    << "FPS: " << averageFPS
                    << " | Frame Time: " << averageFrameTime << " ms"
                    << " | Visible: "
                    << visibility.getVisibleIndices().size()
                    << "/" << data.values.size()
                    << '\n';
                frameCount = 0;
                fpsUpdateTime = currentTime;
            }

            if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        renderer.setDrawOrder(nullptr);
        renderer.setGaussians(nullptr);
        glDeleteBuffers(1, &gridVbo);
        glDeleteVertexArrays(1, &gridVao);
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
