/**
 * @file Texture.h
 *
 * @brief 2D texture loaded with stb_image
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#pragma once
#include <glad/gl.h>
#include <string>

// 2D texture loaded from an image file (png, jpg, ...) with the stb_image library.
// The image is flipped vertically on load (OpenGL has the origin of the uv coordinates in the bottom left corner),
// mipmaps are generated and trilinear filtering is used.
class Texture
{
public:
    explicit Texture(const std::string& path, bool repeat = true);
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    // Binds the texture to the texture unit GL_TEXTURE0 + unit
    void bind(int unit) const;

    int getWidth() const { return width; }
    int getHeight() const { return height; }

private:
    GLuint id;
    int width;
    int height;
};
