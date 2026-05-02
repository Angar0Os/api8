#ifndef API8_DEMO_TEXTURE_H
#define API8_DEMO_TEXTURE_H
#pragma once

#include <filesystem>
#include <cstdint>

namespace graphics
{
    class Texture
    {
    public:
        explicit Texture(const std::filesystem::path& path);
        ~Texture() noexcept;

        Texture(const Texture&)            = delete;
        Texture& operator=(const Texture&) = delete;

        void Bind(uint32_t slot = 0) const;
        void Unbind() const;

        [[nodiscard]] uint32_t GetId()     const { return m_id; }
        [[nodiscard]] int      GetWidth()  const { return m_width; }
        [[nodiscard]] int      GetHeight() const { return m_height; }
        [[nodiscard]] bool     IsValid()   const { return m_id != 0; }

    private:
        uint32_t m_id     = 0;
        int      m_width  = 0;
        int      m_height = 0;
    };
}

#endif //API8_DEMO_TEXTURE_H
