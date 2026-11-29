#version 330 core
// textured.vert - author: Tomas Vyletal (vyl0034). Parts of this file were generated or edited with AI assistance (Claude, Anthropic).

// Vertex shader for textured models (OBJ): position, normal and texture coordinates.

layout(location = 0) in vec3 position;
layout(location = 2) in vec3 normal;
layout(location = 3) in vec2 uv;

uniform mat4 modelMatrix = mat4(1.0);
uniform mat4 viewMatrix = mat4(1.0);
uniform mat4 projectionMatrix = mat4(1.0);

out vec3 worldPosition;
out vec3 worldNormal;
out vec2 vUV;

void main()
{
    vec4 world = modelMatrix * vec4(position, 1.0);
    worldPosition = world.xyz;
    // normal matrix - correct even for non-uniform scaling
    worldNormal = transpose(inverse(mat3(modelMatrix))) * normal;
    vUV = uv;   // texture coordinates are only passed on, the rasterizer interpolates them
    gl_Position = projectionMatrix * viewMatrix * world;
}
