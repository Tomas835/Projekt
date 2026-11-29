#version 330 core
// basic.frag - author: Tomas Vyletal (vyl0034). Parts of this file were generated or edited with AI assistance (Claude, Anthropic).

in vec3 vColor;
out vec4 fragColor;

void main()
{
	fragColor = vec4(vColor, 1.0);
}
