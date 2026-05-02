#ifndef API8_DEMO_SHADER_H
#define API8_DEMO_SHADER_H
#pragma once

#include <string>
#include <filesystem>
#include <optional>

namespace core
{
    enum class ShaderType { Vertex, Fragment, Unknown };

    struct Shader
    {
    public:
        std::string     source;
        ShaderType      type = ShaderType::Unknown;
        std::filesystem::path path;

        [[nodiscard]] bool IsValid() const { return !source.empty() && type != ShaderType::Unknown; }
    private:
    };

    [[nodiscard]] std::optional<Shader> CreateShader(const std::filesystem::path& path);
}

#endif //API8_DEMO_SHADER_H
