#include <graphics/texture.h>

#include <GL/glew.h>
#include <stb_image.h>
#include <iostream>

using namespace graphics;

Texture::Texture(const std::filesystem::path& path)
{
    stbi_set_flip_vertically_on_load(true);

    int channels = 0;
    unsigned char* data = stbi_load(path.c_str(), &m_width, &m_height, &channels, 0);

    if (!data)
    {
        std::cerr << "Failed to load texture: " << path << '\n';
        return;
    }

    const GLenum format = channels == 4 ? GL_RGBA : GL_RGB;

    glCreateTextures(GL_TEXTURE_2D, 1, &m_id);
    glTextureStorage2D(m_id, 1, channels == 4 ? GL_RGBA8 : GL_RGB8, m_width, m_height);
    glTextureSubImage2D(m_id, 0, 0, 0, m_width, m_height, format, GL_UNSIGNED_BYTE, data);

    glTextureParameteri(m_id, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(m_id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(m_id, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(m_id, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    stbi_image_free(data);

    std::cout << "Texture loaded: " << path
              << " (" << m_width << "x" << m_height << " ch:" << channels << ")\n";
}

Texture::~Texture() noexcept
{
    glDeleteTextures(1, &m_id);
}

void Texture::Bind(uint32_t slot) const
{
    glBindTextureUnit(slot, m_id);
}

void Texture::Unbind() const
{
    glBindTextureUnit(0, 0);
}
