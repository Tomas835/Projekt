#version 330 core
// textured_phong.frag - author: Tomas Vyletal (vyl0034). Parts of this file were generated or edited with AI assistance (Claude, Anthropic).

// Phong lighting model where the material color (ka = kd) is taken from the texture:
//   I = Ia * tex + att * (Id * tex * max(N.L, 0) + Is * ks * max(R.V, 0)^h)
// att = 1 / (kc + kl * d + kq * d^2) - attenuation of the point light with the distance d.

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 vUV;

uniform sampler2D textureUnit;

uniform vec3 lightPosition = vec3(0.0);
uniform vec3 lightColor = vec3(1.0);
uniform vec3 lightAttenuation = vec3(1.0, 0.0, 0.0);   // kc, kl, kq
uniform vec3 viewPosition = vec3(0.0);
uniform vec3 ambientLight = vec3(0.35);
uniform float specularStrength = 0.25;
uniform float shininess = 32.0;

out vec4 fragColor;

void main()
{
    vec4 texel = texture(textureUnit, vUV);
    if (texel.a < 0.1) discard;            // fully transparent parts of the texture
    vec3 materialColor = texel.rgb;

    vec3 N = normalize(worldNormal);
    vec3 toLight = lightPosition - worldPosition;
    float d = length(toLight);
    vec3 L = toLight / d;
    vec3 V = normalize(viewPosition - worldPosition);

    float attenuation = 1.0 / (lightAttenuation.x + lightAttenuation.y * d + lightAttenuation.z * d * d);

    float diff = max(dot(N, L), 0.0);
    float spec = 0.0;
    if (diff > 0.0)                        // highlight only on the lit side
    {
        vec3 R = reflect(-L, N);
        spec = pow(max(dot(V, R), 0.0), shininess);
    }

    vec3 ambient = ambientLight * materialColor;
    vec3 diffuse = attenuation * diff * lightColor * materialColor;
    vec3 specular = attenuation * specularStrength * spec * lightColor;

    fragColor = vec4(ambient + diffuse + specular, texel.a);
}
