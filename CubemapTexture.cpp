/**
 * @file Model.h
 *
 * @brief Model - VBO + VAO with the vertex data
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#pragma once
#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

class Model
{
public:
	// Attributes: 0 = position (offset 0),
	//             1 = color (colorOffset, -1 = model has no colors - e.g. textured models),
	//             2 = normal (normalOffset, -1 = model has no normals),
	//             3 = texture coordinates uv (uvOffset, -1 = model has no uv)
	Model(const float* data, int floatCount, int floatsPerVertex = 6, int colorOffset = 3, int normalOffset = -1, int uvOffset = -1);
	void draw() const;

	// Instancing: the buffer with one model matrix per instance is connected to the attributes 4, 5, 6, 7
	// (a mat4 takes 4 vec4 attributes), the divisor 1 means "next value for every instance, not for every vertex".
	void setInstanceBuffer(GLuint instanceVbo);
	void drawInstanced(int instanceCount) const;   // all instances with ONE draw call

private:
	GLuint vbo;
	GLuint vao;
	int vertexCount;
};
