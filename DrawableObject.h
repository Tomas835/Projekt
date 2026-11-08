#pragma once
#include "Model.h"
#include "ShaderProgram.h"
#include "Texture.h"
#include "Transform.h"

class DrawableObject
{
public:
    // texture is optional (nullptr = object without a texture); it is borrowed from the Application,
    // so one texture can be shared by several objects (e.g. all chairs in the classroom)
    DrawableObject(Model* model, ShaderProgram* program, TransformPtr transform = nullptr, Texture* texture = nullptr);

    void setTransform(TransformPtr newTransform);
    void setTexture(Texture* newTexture);
    glm::mat4 modelMatrix(float time) const;
    void draw(float time) const;

private:
    Model* model;
    ShaderProgram* program;
    TransformPtr transform;
    Texture* texture;
};
