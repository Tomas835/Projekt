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
