#version 330 core

in vec3 direction;

uniform samplerCube skybox;   // cube map texture (6 images), texture unit 0

out vec4 fragColor;

void main()
{
    // the cube map is sampled with a 3D direction vector, not with uv coordinates
    fragColor = texture(skybox, direction);
}
