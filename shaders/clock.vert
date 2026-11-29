#version 330 core
// clock.vert - author: Tomas Vyletal (vyl0034). Parts of this file were generated or edited with AI assistance (Claude, Anthropic).

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;   // the vertex color also tells which part of the clock it is

uniform mat4 modelMatrix = mat4(1.0);
uniform mat4 viewMatrix = mat4(1.0);
uniform mat4 projectionMatrix = mat4(1.0);

// Time in seconds since midnight (set by the application).
uniform float clockSeconds = 0.0;

out vec3 vColor;

const float TWO_PI = 6.28318530718;

// Rotation of a point around the Z axis (the centre of the clock is in the model origin).
vec3 rotateZ(vec3 p, float angle)
{
    float c = cos(angle);
    float s = sin(angle);
    return vec3(p.x * c - p.y * s, p.x * s + p.y * c, p.z);
}

bool isColor(vec3 a, vec3 b)
{
    return all(lessThan(abs(a - b), vec3(0.1)));
}

void main()
{
    vec3 p = position;
    vec3 outColor = color;

    // The parts of the clock are recognized by the vertex color:
    //   red = second hand, green = minute hand, blue = hour hand,
    //   the rest (black, white, yellow, cream) does not rotate.
    // The clock is seen from the front (from -Z, the X axis points left on the screen), so a positive
    // rotation around +Z goes clockwise.
    if (isColor(color, vec3(1.0, 0.0, 0.0)))
    {
        p = rotateZ(p, TWO_PI * mod(clockSeconds, 60.0) / 60.0);
        outColor = vec3(0.85, 0.1, 0.1);
    }
    else if (isColor(color, vec3(0.0, 1.0, 0.0)))
    {
        p = rotateZ(p, TWO_PI * mod(clockSeconds, 3600.0) / 3600.0);
        outColor = vec3(0.08);
    }
    else if (isColor(color, vec3(0.0, 0.0, 1.0)))
    {
        p = rotateZ(p, TWO_PI * mod(clockSeconds, 43200.0) / 43200.0);
        outColor = vec3(0.08);
    }

    vColor = outColor;
    gl_Position = projectionMatrix * viewMatrix * modelMatrix * vec4(p, 1.0);
}
