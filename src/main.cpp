#include <iostream>
#include "gaussian/PlyLoader.hpp"
#include "render/GaussianRenderer.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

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
}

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

    try
    {
        render::GaussianRenderer renderer;
        renderer.initialize(std::filesystem::path(IGS_SHADER_DIR));

        gaussian::GaussianSet data;
        if (argc > 1)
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
        const glm::mat4 view = glm::lookAt(glm::vec3(0.0f, 0.0f, 2.2f), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        const glm::mat4 projection = glm::perspective(glm::radians(45.0f), 1280.0f / 720.0f, 0.01f, 100.0f);

        while (glfwWindowShouldClose(window) == GLFW_FALSE)
        {
            glfwPollEvents();
            glViewport(0, 0, 1280, 720);
            glClearColor(0.025f, 0.03f, 0.05f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            renderer.draw(view, projection);
            glfwSwapBuffers(window);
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
