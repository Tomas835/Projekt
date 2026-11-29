/**
 * @file Texture.cpp
 *
 * @brief 2D texture loaded with stb_image
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#include "Texture.h"
#include <stb_image.h>
#include <iostream>

Texture::Texture(const std::string& path, bool repeat)
    : id(0), width(0), height(0)
{
    stbi_set_flip_vertically_on_load(true);   // image row 0 is the top, OpenGL v = 0 is the bottom
    int channels = 0;
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 4);   // always RGBA

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    if (data)
    {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
        std::cout << "Texture " << path << ": " << width << " x " << height << std::endl;
    }
    else
    {
        // a missing texture is shown in magenta, so it is easy to spot
        std::cerr << "Cannot load the texture " << path << ": " << stbi_failure_reason() << std::endl;
        const unsigned char magenta[4] = { 255, 0, 255, 255 };
        width = height = 1;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, magenta);
    }

    glGenerateMipmap(GL_TEXTURE_2D);
    const GLint wrap = repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
}

Texture::~Texture()
{
    if (id != 0)
        glDeleteTextures(1, &id);
}

void Texture::bind(int unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, id);
}
