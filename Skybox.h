#pragma once
#include "CubemapTexture.h"
#include "Model.h"
#include "ShaderProgram.h"

// Skybox = unit cube around the camera textured with a cube map.
// It is drawn first in the scene with depth writes disabled, so every other object is drawn over it.
// The shader removes the translation from the view matrix (mat4(mat3(viewMatrix))), so the camera
// can never reach the "walls" of the sky - only its rotation is applied.
class Skybox
{
public:
    Skybox(Model* cube, ShaderProgram* program, CubemapTexture* texture);
    void draw() const;

private:
    Model* cube;              // borrowed from the Application
    ShaderProgram* program;   // borrowed
    CubemapTexture* texture;  // borrowed
};
