#version 330 core
// textured.frag - author: Tomas Vyletal (vyl0034). Parts of this file were generated or edited with AI assistance (Claude, Anthropic).

// Texture only (no lighting) - the color of the fragment is read from the texture at the interpolated uv.

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 vUV;

uniform sampler2D textureUnit;   // texture unit 0 (set by DrawableObject)

out vec4 fragColor;

void main()
{
    fragColor = texture(textureUnit, vUV);
}
