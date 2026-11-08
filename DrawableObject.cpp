#include "DrawableObject.h"

DrawableObject::DrawableObject(Model* model, ShaderProgram* program, TransformPtr transform, Texture* texture)
    : model(model), program(program), transform(std::move(transform)), texture(texture) {}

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
