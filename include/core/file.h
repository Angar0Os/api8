#ifndef API8_DEMO_FILE_H
#define API8_DEMO_FILE_H
#pragma once

#include <filesystem>
#include <functional>

#include <core/shader.h>

namespace graphics { class Renderer; }
namespace core     { class Window;   }

namespace core
{
    enum class FileStatus { Modified, Unchanged };

    class File
    {
    public:
        explicit File(std::filesystem::path vsPath, std::filesystem::path fsPath);
        ~File() noexcept = default;

        void Update(graphics::Renderer& renderer, const Window& window, float time);
        void OnReload(std::function<void(uint32_t)> callback);
    private:
        std::filesystem::path m_vsPath;
        std::filesystem::path m_fsPath;

        std::filesystem::file_time_type m_vsLastWrite;
        std::filesystem::file_time_type m_fsLastWrite;

        std::function<void(uint32_t)>   m_onReload;

        [[nodiscard]] FileStatus CheckModification();
    };
}

#endif //API8_DEMO_FILE_H
