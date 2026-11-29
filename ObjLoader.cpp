/**
 * @file CubemapTexture.cpp
 *
 * @brief Cube map texture for the skybox
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#include "CubemapTexture.h"
#include <stb_image.h>
#include <iostream>

CubemapTexture::CubemapTexture(const std::string& directory, const std::string& extension)
    : id(0)
{
    static const char* faces[6] = { "posx", "negx", "posy", "negy", "posz", "negz" };

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // cube map faces use the "top-left origin" convention (RenderMan) -> the images are NOT flipped
    stbi_set_flip_vertically_on_load(false);
    for (int i = 0; i < 6; ++i)
    {
        const std::string path = directory + "/" + faces[i] + extension;
        int width = 0, height = 0, channels = 0;
        unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 4);
        if (data)
        {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
            stbi_image_free(data);
        }
        else
        {
            std::cerr << "Cannot load the skybox face " << path << ": " << stbi_failure_reason() << std::endl;
            const unsigned char magenta[4] = { 255, 0, 255, 255 };
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, magenta);
        }
    }
    std::cout << "Skybox " << directory << " loaded" << std::endl;

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // clamp to edge - no visible seams between the faces
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

CubemapTexture::~CubemapTexture()
{
    if (id != 0)
        glDeleteTextures(1, &id);
}

void CubemapTexture::bind(int unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id);
}
