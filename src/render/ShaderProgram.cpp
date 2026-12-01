#include "render/ShaderProgram.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace
{
std::string readText(const std::filesystem::path& path)
{
    std::ifstream input(path);
    if (!input)
    {
        throw std::runtime_error("could not read shader " + path.string());
    }
    std::ostringstream content;
    content << input.rdbuf();
    return content.str();
}
}

namespace render
{
ShaderProgram::~ShaderProgram()
{
    if (program_ != 0)
    {
        glDeleteProgram(program_);
    }
}

GLuint ShaderProgram::compile(GLenum type, const std::string& source) const
{
    const GLuint shader = glCreateShader(type);
    const char* text = source.c_str();
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == GL_FALSE)
    {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<std::size_t>(length), '\0');
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error("shader compilation failed " + log);
    }
    return shader;
}

void ShaderProgram::load(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath)
{
    const GLuint vertex = compile(GL_VERTEX_SHADER, readText(vertexPath));
    const GLuint fragment = compile(GL_FRAGMENT_SHADER, readText(fragmentPath));
    const GLuint nextProgram = glCreateProgram();
    glAttachShader(nextProgram, vertex);
    glAttachShader(nextProgram, fragment);
    glLinkProgram(nextProgram);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    GLint success = GL_FALSE;
    glGetProgramiv(nextProgram, GL_LINK_STATUS, &success);
    if (success == GL_FALSE)
    {
        GLint length = 0;
        glGetProgramiv(nextProgram, GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<std::size_t>(length), '\0');
        glGetProgramInfoLog(nextProgram, length, nullptr, log.data());
        glDeleteProgram(nextProgram);
        throw std::runtime_error("shader linking failed " + log);
    }
    if (program_ != 0)
    {
        glDeleteProgram(program_);
    }
    program_ = nextProgram;
}

void ShaderProgram::use() const
{
    glUseProgram(program_);
}
}
