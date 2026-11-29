/**
 * @file InstancedObject.h
 *
 * @brief Many copies of one model drawn with a single draw call (instancing)
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#pragma once
#include "Model.h"
#include "ShaderProgram.h"
#include <glm/glm.hpp>
#include <vector>

// The model matrices of all instances are stored in one VBO on the graphics card. The vertex shader
// (instanced.vert) reads the matrix of the current instance from the attributes 4..7.
// The model must not be shared with another InstancedObject - its VAO holds this instance buffer.
class InstancedObject
{
public:
    InstancedObject(Model* model, ShaderProgram* program);
    ~InstancedObject();

    InstancedObject(const InstancedObject&) = delete;
    InstancedObject& operator=(const InstancedObject&) = delete;

    void setMatrices(const std::vector<glm::mat4>& matrices);   // uploads the matrices into the VBO
    void draw() const;                                           // one glDrawArraysInstanced call
    int getCount() const { return count; }

private:
    Model* model;              // borrowed
    ShaderProgram* program;    // borrowed
    GLuint vbo;
    int count;
};
