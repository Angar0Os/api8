#include <core/file.h>
#include <graphics/renderer.h>

#include <iostream>
#include <GL/glew.h>

core::File::File(std::filesystem::path vsPath, std::filesystem::path fsPath)
    : m_vsPath(std::move(vsPath))
    , m_fsPath(std::move(fsPath))
    , m_vsLastWrite(std::filesystem::last_write_time(m_vsPath))
    , m_fsLastWrite(std::filesystem::last_write_time(m_fsPath))
{}

void core::File::OnReload(std::function<void(uint32_t)> callback)
{
    m_onReload = std::move(callback);
}

core::FileStatus core::File::CheckModification()
{
    const auto vsWrite = std::filesystem::last_write_time(m_vsPath);
    const auto fsWrite = std::filesystem::last_write_time(m_fsPath);

    if (vsWrite != m_vsLastWrite || fsWrite != m_fsLastWrite)
    {
        m_vsLastWrite = vsWrite;
        m_fsLastWrite = fsWrite;
        return FileStatus::Modified;
    }

    return FileStatus::Unchanged;
}

void core::File::Update(graphics::Renderer& renderer, const Window& window, float time)
{
    if (CheckModification() == FileStatus::Modified)
    {
        auto vs = CreateShader(m_vsPath);
        auto fs = CreateShader(m_fsPath);

        if (!vs || !fs)
        {
            std::cerr << "Hot-reload failed: could not read shader files\n";
            return;
        }

        auto shader = graphics::Renderer::CreateShader(vs->source, fs->source);
        if (!shader)
        {
            std::cerr << "Hot-reload failed: could not compile shaders\n";
            return;
        }

        renderer.SetShader(*shader, window);

        if (m_onReload)
        {
            m_onReload(*shader);
        }
    }

    glProgramUniform1f(renderer.m_shader,
    glGetUniformLocation(renderer.m_shader, "iTime"),
    time);
}
