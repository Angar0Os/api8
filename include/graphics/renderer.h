#ifndef API8_DEMO_RENDERER_H
#define API8_DEMO_RENDERER_H
#pragma once

#include <core/shader.h>

#include <string>
#include <cstdint>
#include <filesystem>
#include <optional>

namespace core { class Window; }

namespace graphics
{
    class Renderer
    {
    public:
        uint32_t m_shader = 0;

        explicit Renderer(const core::Window& window, const core::Shader& vs, const core::Shader& fs);
        ~Renderer() noexcept;

        void SetShader(uint32_t shader, const core::Window& window);
        void Render();

        [[nodiscard]] static std::optional<uint32_t> CreateShader(const std::string& vertexShader, const std::string& fragmentShader);
    private:
        uint32_t m_vao          = 0;
        uint32_t m_vertexBuffer = 0;
        uint32_t m_ebo          = 0;

        [[nodiscard]] static std::optional<uint32_t> CompileShader(uint32_t type, const std::string& source);
        [[nodiscard]] static std::optional<std::string> ReadFile(const std::filesystem::path& path);
    };
}

#endif //API8_DEMO_RENDERER_H
