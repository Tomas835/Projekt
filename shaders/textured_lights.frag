#version 330 core
// textured_lights.frag - author: Tomas Vyletal (vyl0034). Parts of this file were generated or edited with AI assistance (Claude, Anthropic).

// Phong lighting with MORE light sources of different types (material color = texture):
//   I = Ia * kd + sum over the lights [ att * spot * (Id * kd * max(N.L, 0) + Is * ks * max(R.V, 0)^h) ]
//
//   type 0 - POINT light:       L = direction to the light, attenuation 1 / (kc + kl * d + kq * d^2)
//   type 1 - DIRECTIONAL light: L = -direction (parallel rays, e.g. the moon), no attenuation
//   type 2 - SPOT light:        like the point light, but only inside a cone around "direction";
//                               spotFactor() softens the light towards the edge of the cone (variants 0..3)

#define MAX_LIGHTS 16

struct Light
{
    int type;              // 0 = point, 1 = directional, 2 = spot
    vec3 position;         // point, spot
    vec3 direction;        // directional, spot: direction in which the light shines (normalized)
    vec3 color;            // Id = Is (the intensity is included)
    vec3 attenuation;      // kc, kl, kq
    float innerCos;        // spot: cos(angle) where the full intensity ends
    float outerCos;        // spot: cos(angle) where the light ends (edge of the cone)
    float spotExponent;    // spot, variant 3 only
};

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 vUV;

uniform sampler2D textureUnit;

uniform Light lights[MAX_LIGHTS];
uniform int lightCount = 0;
uniform int spotMode = 2;                               // falloff of the spot light cone (key B)
uniform vec3 viewPosition = vec3(0.0);
uniform vec3 ambientLight = vec3(0.012, 0.016, 0.035);  // Ia: very weak bluish night ambient
uniform vec3 materialTint = vec3(1.0);                    // multiplies the texture color (e.g. darker, less saturated grass)
uniform float specularStrength = 0.05;                  // material: ks
uniform float shininess = 8.0;                          // material: size of the highlight
uniform vec3 fogColor = vec3(0.01, 0.015, 0.04);        // must match the clear color of the scene
uniform float fogDensity = 0.025;

out vec4 fragColor;

// Intensity of the spot light (0..1) for the angle between the axis of the cone and the direction to the fragment.
float spotFactor(float cosAngle, Light l)
{
    float edge = max(l.innerCos - l.outerCos, 1e-4);
    float t = clamp((cosAngle - l.outerCos) / edge, 0.0, 1.0);
    if (spotMode == 0) return cosAngle >= l.outerCos ? 1.0 : 0.0;                   // 0: hard edge (cut-off)
    if (spotMode == 1) return t;                                                    // 1: linear falloff inner -> outer
    if (spotMode == 2) return t * t * (3.0 - 2.0 * t);                              // 2: smoothstep (natural soft edge)
    return cosAngle >= l.outerCos ? pow(max(cosAngle, 0.0), l.spotExponent) : 0.0;  // 3: cos^n (fixed pipeline)
}

vec3 computeLight(Light l, vec3 N, vec3 V, vec3 material)
{
    vec3 L;
    float attenuation = 1.0;
    if (l.type == 1)
    {
        L = normalize(-l.direction);
    }
    else
    {
        vec3 toLight = l.position - worldPosition;
        float d = length(toLight);
        L = toLight / d;
        attenuation = 1.0 / (l.attenuation.x + l.attenuation.y * d + l.attenuation.z * d * d);
    }

    float spot = 1.0;
    if (l.type == 2)
        spot = spotFactor(dot(-L, normalize(l.direction)), l);

    float diff = max(dot(N, L), 0.0);
    float spec = 0.0;
    if (diff > 0.0)   // no highlight on the side facing away from the light
    {
        vec3 R = reflect(-L, N);
        spec = pow(max(dot(V, R), 0.0), shininess);
    }
    return attenuation * spot * l.color * (diff * material + specularStrength * spec);
}

void main()
{
    vec4 texel = texture(textureUnit, vUV);
    if (texel.a < 0.1) discard;                         // fully transparent parts of the texture
    vec3 material = texel.rgb * materialTint;

    vec3 N = normalize(worldNormal);
    vec3 V = normalize(viewPosition - worldPosition);

    vec3 color = ambientLight * material;
    for (int i = 0; i < lightCount; ++i)
        color += computeLight(lights[i], N, V, material);

    color = 1.0 - exp(-1.3 * color);                    // soft tone mapping: strong lights do not burn out

    float fog = exp(-pow(fogDensity * length(viewPosition - worldPosition), 2.0));
    fragColor = vec4(mix(fogColor, color, fog), 1.0);
}
