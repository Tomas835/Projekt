#version 330 core
// skybox.vert - author: Tomas Vyletal (vyl0034). Parts of this file were generated or edited with AI assistance (Claude, Anthropic).

// Skybox: the cube vertex position is used directly as the direction into the cube map.

layout(location = 0) in vec3 position;

uniform mat4 viewMatrix = mat4(1.0);
uniform mat4 projectionMatrix = mat4(1.0);

out vec3 direction;

void main()
{
    direction = position;
    // mat4(mat3(V)) keeps only the rotation of the camera -> the sky "moves" with the camera
    // and the camera can never get closer to it
    vec4 clip = projectionMatrix * mat4(mat3(viewMatrix)) * vec4(position, 1.0);
    // z = w -> after the perspective division the depth is 1.0 (the sky lies on the far plane)
    gl_Position = clip.xyww;
}
