/**
 * @file DrawableObject.cpp
 *
 * @brief Drawable object = model + shader program + transformation (+ texture, id for picking)
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#include "DrawableObject.h"

DrawableObject::DrawableObject(Model* model, ShaderProgram* program, TransformPtr transform, Texture* texture)
    : model(model), program(program), transform(std::move(transform)), texture(texture),
    id(0), kind(ObjectKind::Scenery), label("object") {}

void DrawableObject::setTransform(TransformPtr newTransform)
{
    transform = std::move(newTransform);
}

void DrawableObject::setTexture(Texture* newTexture)
{
    texture = newTexture;
}

glm::mat4 DrawableObject::modelMatrix(float time) const
{
    return transform ? transform->matrix(time) : glm::mat4(1.0f);
}

void DrawableObject::draw(float time) const
{
    // Picking: the id of the object is the reference value of the stencil test. The test always passes and the
    // operation GL_REPLACE (set in Application::initialization: keep, keep, replace) writes the id into the stencil
    // buffer for every fragment that passes the depth test -> after the scene is drawn, every pixel holds the id
    // of the nearest object. An id > 255 does not fit into 8 bits, so such an object is written as 0 (not pickable).
    glStencilFunc(GL_ALWAYS, id <= 255 ? static_cast<GLint>(id) : 0, 0xFF);

    program->use();
    program->setUniform("modelMatrix", modelMatrix(time));
    if (texture)
    {
        // the texture is bound to texture unit 0 and the sampler in the shader reads from unit 0
        texture->bind(0);
        program->setUniform("textureUnit", 0);
    }
    model->draw();
}

void DrawableObject::drawOutline(ShaderProgram* outlineProgram, float time, float grow) const
{
    // outline = silhouette of the enlarged model minus the pixels where the original object is (stencil == id)
    glStencilFunc(GL_NOTEQUAL, static_cast<GLint>(id), 0xFF);
    glStencilMask(0x00);                    // the outline itself must not change the stencil buffer

    outlineProgram->use();
    outlineProgram->setUniform("modelMatrix", modelMatrix(time) * glm::scale(glm::mat4(1.0f), glm::vec3(grow)));
    model->draw();

    glStencilMask(0xFF);
}
