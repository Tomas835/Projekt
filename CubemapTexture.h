/**
 * @file CubemapTexture.h
 *
 * @brief Cube map texture for the skybox
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#pragma once
#include <glad/gl.h>
#include <string>

// Cube map texture (6 square images) for the skybox.
// The directory must contain posx, negx, posy, negy, posz, negz with the given extension (e.g. ".jpg").
// The faces are uploaded to GL_TEXTURE_CUBE_MAP_POSITIVE_X + i in the order +X, -X, +Y, -Y, +Z, -Z.
class CubemapTexture
{
public:
    CubemapTexture(const std::string& directory, const std::string& extension = ".jpg");
    ~CubemapTexture();

    CubemapTexture(const CubemapTexture&) = delete;
    CubemapTexture& operator=(const CubemapTexture&) = delete;

    void bind(int unit) const;

private:
    GLuint id;
};
