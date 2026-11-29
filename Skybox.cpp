/**
 * @file Skybox.cpp
 *
 * @brief Skybox - unit cube with a cube map drawn behind the scene
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#include "Skybox.h"

Skybox::Skybox(Model* cube, ShaderProgram* program, CubemapTexture* texture)
    : cube(cube), program(program), texture(texture) {}

void Skybox::draw() const
{
    glDepthMask(GL_FALSE);        // the sky does not write depth -> everything else is drawn in front of it
    glDepthFunc(GL_LEQUAL);       // the vertex shader puts the sky to depth 1.0 (far plane)

    program->use();
    texture->bind(0);
    program->setUniform("skybox", 0);
    cube->draw();

    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
}
