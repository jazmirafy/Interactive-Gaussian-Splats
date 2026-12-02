#pragma once

#include <filesystem>

#include <glad/glad.h>
#include <glm/mat4x4.hpp>

namespace render
{
class ShaderProgram
{
public:
    ShaderProgram() = default;
    ~ShaderProgram();
    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;

    void load(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath);
    void use() const;
    GLuint id() const { return program_; }

private:
    GLuint compile(GLenum type, const std::string& source) const;
    GLuint program_{0};
};
}
