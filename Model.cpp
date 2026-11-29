/**
 * @file Model.cpp
 *
 * @brief Model - VBO + VAO with the vertex data
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#include "Model.h"

Model::Model(const float* data, int floatCount, int floatsPerVertex, int colorOffset, int normalOffset, int uvOffset)
{
	vertexCount = floatCount / floatsPerVertex;
	const GLsizei stride = floatsPerVertex * sizeof(float);

	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, floatCount * sizeof(float), data, GL_STATIC_DRAW);

	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);

	if (colorOffset >= 0)
	{
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(colorOffset * sizeof(float)));
	}

	if (normalOffset >= 0)
	{
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, (void*)(normalOffset * sizeof(float)));
	}

	// texture coordinates (u, v) - 2 components
	if (uvOffset >= 0)
	{
		glEnableVertexAttribArray(3);
		glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, stride, (void*)(uvOffset * sizeof(float)));
	}

	glBindVertexArray(0);
}

void Model::draw() const
{
	glBindVertexArray(vao);
	glDrawArrays(GL_TRIANGLES, 0, vertexCount);
}

void Model::setInstanceBuffer(GLuint instanceVbo)
{
	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, instanceVbo);
	for (int column = 0; column < 4; ++column)
	{
		const GLuint location = 4 + column;
		glEnableVertexAttribArray(location);
		glVertexAttribPointer(location, 4, GL_FLOAT, GL_FALSE, sizeof(float) * 16, (void*)(sizeof(float) * 4 * column));
		glVertexAttribDivisor(location, 1);
	}
	glBindVertexArray(0);
}

void Model::drawInstanced(int instanceCount) const
{
	glBindVertexArray(vao);
	glDrawArraysInstanced(GL_TRIANGLES, 0, vertexCount, instanceCount);
}
