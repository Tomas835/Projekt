#version 330 core
// basic.vert - author: Tomas Vyletal (vyl0034). Parts of this file were generated or edited with AI assistance (Claude, Anthropic).

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;

uniform mat4 modelMatrix = mat4(1.0);
uniform mat4 viewMatrix = mat4(1.0);
uniform mat4 projectionMatrix = mat4(1.0);

out vec3 vColor;

void main()
{
    vColor = color;
    gl_Position = projectionMatrix * viewMatrix * modelMatrix * vec4(position, 1.0);
}