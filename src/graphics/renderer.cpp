#include <graphics/renderer.h>
#include <core/window.h>

#include <iostream>
#include <fstream>
#include <cmath>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

using namespace graphics;

Renderer::Renderer(const core::Window& window, const core::Shader& vs, const core::Shader& fs)
{
    constexpr float positions[] = {
        1.0f,  1.0f,
        1.0f, -1.0f,
       -1.0f, -1.0f,
       -1.0f,  1.0f
   };

    constexpr unsigned int indices[] = {
        0, 1, 2,
        0, 2, 3
    };

    glCreateBuffers(1, &m_vertexBuffer);
    glNamedBufferStorage(m_vertexBuffer, sizeof(positions), positions, 0);

    glCreateBuffers(1, &m_ebo);
    glNamedBufferStorage(m_ebo, sizeof(indices), indices, 0);

    glCreateVertexArrays(1, &m_vao);
    glEnableVertexArrayAttrib(m_vao, 0);
    glVertexArrayVertexBuffer(m_vao, 0, m_vertexBuffer, 0, 2 * sizeof(float));
    glVertexArrayAttribBinding(m_vao, 0, 0);
    glVertexArrayAttribFormat(m_vao, 0, 2, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayElementBuffer(m_vao, m_ebo);

    auto shader = CreateShader(vs.source, fs.source);
    if (!shader)
    {
        std::cerr << "Failed to create shader program\n";
        return;
    }

    m_shader = *shader;
    glUseProgram(m_shader);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const auto [width, height] = window.GetWindowSize();
    glProgramUniform2f(m_shader, 0, static_cast<float>(width), static_cast<float>(height));
}

Renderer::~Renderer() noexcept
{
    glDeleteProgram(m_shader);
    glDeleteBuffers(1, &m_vertexBuffer);
    glDeleteBuffers(1, &m_ebo);
    glDeleteVertexArrays(1, &m_vao);
}

void Renderer::Render()
{
    glClear(GL_COLOR_BUFFER_BIT);

    glBindVertexArray(m_vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void Renderer::SetShader(uint32_t shader, const core::Window& window)
{
    glDeleteProgram(m_shader);
    m_shader = shader;
    glUseProgram(m_shader);

    const auto [width, height] = window.GetWindowSize();
    glProgramUniform2f(m_shader, 0, static_cast<float>(width), static_cast<float>(height));
}

std::optional<std::string> Renderer::ReadFile(const std::filesystem::path& path)
{
    if (!std::filesystem::exists(path))
    {
        std::cerr << "Shader file not found: " << path << '\n';
        return std::nullopt;
    }

    std::ifstream file(path);
    if (!file)
    {
        std::cerr << "Cannot open shader file: " << path << '\n';
        return std::nullopt;
    }

    return std::string{ std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>() };
}

std::optional<uint32_t> Renderer::CompileShader(uint32_t type, const std::string& source)
{
    const uint32_t id  = glCreateShader(type);
    const char*    src = source.c_str();

    glShaderSource(id, 1, &src, nullptr);
    glCompileShader(id);

    int result;
    glGetShaderiv(id, GL_COMPILE_STATUS, &result);
    if (result == GL_FALSE)
    {
        int length;
        glGetShaderiv(id, GL_INFO_LOG_LENGTH, &length);

        std::string message(length, '\0');
        glGetShaderInfoLog(id, length, &length, message.data());

        std::cerr << "Failed to compile "
                  << (type == GL_VERTEX_SHADER ? "vertex" : "fragment")
                  << " shader:\n" << message << '\n';

        glDeleteShader(id);
        return std::nullopt;
    }

    return id;
}

std::optional<uint32_t> Renderer::CreateShader(const std::string& vertexShader, const std::string& fragmentShader)
{
    const auto vs = CompileShader(GL_VERTEX_SHADER,   vertexShader);
    const auto fs = CompileShader(GL_FRAGMENT_SHADER, fragmentShader);

    if (!vs || !fs) return std::nullopt;

    const uint32_t program = glCreateProgram();
    glAttachShader(program, *vs);
    glAttachShader(program, *fs);
    glLinkProgram(program);
    glValidateProgram(program);

    glDeleteShader(*vs);
    glDeleteShader(*fs);

    return program;
}