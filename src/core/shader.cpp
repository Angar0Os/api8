#include <core/shader.h>

#include <iostream>
#include <fstream>

static core::ShaderType DeduceType(const std::filesystem::path& path)
{
    const auto ext = path.extension().string();

    if (ext == ".vs") return core::ShaderType::Vertex;
    if (ext == ".fs") return core::ShaderType::Fragment;

    return core::ShaderType::Unknown;
}

std::optional<core::Shader> core::CreateShader(const std::filesystem::path& path)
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

    const core::ShaderType type = DeduceType(path);
    if (type == core::ShaderType::Unknown)
    {
        std::cerr << "Unknown shader extension: " << path.extension() << '\n';
        return std::nullopt;
    }

    return core::Shader{
        .source = std::string{ std::istreambuf_iterator<char>(file),
                               std::istreambuf_iterator<char>() },
        .type   = type,
        .path   = path
    };
}