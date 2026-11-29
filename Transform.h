/**
 * @file ModelFactory.cpp
 *
 * @brief Functions that build the models (VBO + VAO) from the vertex arrays
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#include "ModelFactory.h"
#include "ResourceIds.h"
#include "ProceduralModels.h"
#include "models/clock.h"
#include "models/sphere.h"
#include "models/vyl0034_logo.h"
#include <cmath>
#include <iterator>

namespace ModelFactory
{

Model* makeModel(std::vector<float> data)
{
    Model* model = new Model(data.data(), static_cast<int>(data.size()));
    return model;
}

void addTriangle(std::vector<float>& data,
    float x1, float y1, float z1,
    float x2, float y2, float z2,
    float x3, float y3, float z3,
    float r, float g, float b)
{
    const float v[] = {
        x1,y1,z1,r,g,b, x2,y2,z2,r,g,b, x3,y3,z3,r,g,b
    };
    data.insert(data.end(), std::begin(v), std::end(v));
}

// Square made of two triangles; the fourth vertex (top left) is yellow (exercise 2)
Model* createSquareModel()
{
    const float data[] = {
        // position             color
        -0.5f, -0.5f, 0.0f,     1.0f, 0.0f, 0.0f,   // bottom left  - red
         0.5f, -0.5f, 0.0f,     0.0f, 1.0f, 0.0f,   // bottom right - green
         0.5f,  0.5f, 0.0f,     0.0f, 0.0f, 1.0f,   // top right    - blue
        -0.5f, -0.5f, 0.0f,     1.0f, 0.0f, 0.0f,
         0.5f,  0.5f, 0.0f,     0.0f, 0.0f, 1.0f,
        -0.5f,  0.5f, 0.0f,     1.0f, 1.0f, 0.0f,   // top left     - yellow (4th vertex)
    };
    return new Model(data, static_cast<int>(sizeof(data) / sizeof(float)));
}

Model* createTriangleModel()
{
    std::vector<float> d;
    addTriangle(d, 0.0f, 0.55f, 0.0f, -0.5f, -0.45f, 0.0f, 0.5f, -0.45f, 0.0f,
        0.95f, 0.25f, 0.10f);
    return makeModel(d);
}



Model* createClockModel()
{
    std::vector<float> data(clockModel, clockModel + sizeof(clockModel) / sizeof(float));
    for (size_t i = 0; i + 8 < data.size(); i += 9)
    {
        data[i] = -data[i];
        data[i + 3] = -data[i + 3];
    }

    const int seg = 48;
    const float radius = 0.93f, z = -0.012f;
    const float color[3] = { 0.95f, 0.92f, 0.80f };
    auto addVertex = [&](float x, float y) {
        data.insert(data.end(), { x, y, z, 0.0f, 0.0f, -1.0f, color[0], color[1], color[2] });
        };
    for (int i = 0; i < seg; ++i)
    {
        const float a0 = 2.0f * PI * i / seg, a1 = 2.0f * PI * (i + 1) / seg;
        addVertex(0.0f, 0.0f);
        addVertex(radius * std::cos(a0), radius * std::sin(a0));
        addVertex(radius * std::cos(a1), radius * std::sin(a1));
    }
    return new Model(data.data(), static_cast<int>(data.size()), 9, 6);
}

// sphere.h stores position + normal (6 floats); lighting needs position + color + normal (9 floats)
Model* createLitSphere(const glm::vec3& color)
{
    const int count = static_cast<int>(sizeof(sphere) / sizeof(float));
    std::vector<float> data;
    data.reserve(count / 6 * 9);
    for (int i = 0; i + 5 < count; i += 6)
    {
        data.insert(data.end(), { sphere[i], sphere[i + 1], sphere[i + 2],
            color.r, color.g, color.b,
            sphere[i + 3], sphere[i + 4], sphere[i + 5] });
    }
    return new Model(data.data(), static_cast<int>(data.size()), 9, 3, 6);
}

Model* createSignatureModel()
{
    return new Model(vyl0034_logo, static_cast<int>(sizeof(vyl0034_logo) / sizeof(float)));
}

// Horizontal square [-1, 1] x [-1, 1] in the plane y = 0 with the normal +Y and uv coordinates 0..tiles.
// uv > 1 together with GL_REPEAT repeats the texture (e.g. wooden boards on the ground).
Model* createTexturedPlane(float tiles)
{
    const float t = tiles;
    const float data[] = {
        // position          normal            uv
        -1.0f, 0.0f,  1.0f,  0.0f, 1.0f, 0.0f,  0.0f, 0.0f,
         1.0f, 0.0f,  1.0f,  0.0f, 1.0f, 0.0f,  t,    0.0f,
         1.0f, 0.0f, -1.0f,  0.0f, 1.0f, 0.0f,  t,    t,
        -1.0f, 0.0f,  1.0f,  0.0f, 1.0f, 0.0f,  0.0f, 0.0f,
         1.0f, 0.0f, -1.0f,  0.0f, 1.0f, 0.0f,  t,    t,
        -1.0f, 0.0f, -1.0f,  0.0f, 1.0f, 0.0f,  0.0f, t,
    };
    return new Model(data, static_cast<int>(sizeof(data) / sizeof(float)), 8, -1, 3, 6);
}
}

namespace
{
    // Box (center, size) with a simple baked shading: the top is the brightest, the bottom the darkest,
    // so the box looks 3D even with the unlit vertex color shader. 6 floats per vertex (position, color).
    void addBox(std::vector<float>& d, const glm::vec3& c, const glm::vec3& size, const glm::vec3& color)
    {
        const glm::vec3 h = size * 0.5f;
        const glm::vec3 v[8] = {
            c + glm::vec3(-h.x, -h.y, -h.z), c + glm::vec3(h.x, -h.y, -h.z), c + glm::vec3(h.x, h.y, -h.z), c + glm::vec3(-h.x, h.y, -h.z),
            c + glm::vec3(-h.x, -h.y,  h.z), c + glm::vec3(h.x, -h.y,  h.z), c + glm::vec3(h.x, h.y,  h.z), c + glm::vec3(-h.x, h.y,  h.z) };
        // faces: 4 corners + brightness
        const int faces[6][4] = { {4, 5, 6, 7}, {1, 0, 3, 2}, {5, 1, 2, 6}, {0, 4, 7, 3}, {7, 6, 2, 3}, {0, 1, 5, 4} };
        const float shade[6] = { 0.85f, 0.7f, 0.75f, 0.65f, 1.0f, 0.45f };   // +Z, -Z, +X, -X, top, bottom
        for (int f = 0; f < 6; ++f)
        {
            const glm::vec3 col = color * shade[f];
            const int order[6] = { 0, 1, 2, 0, 2, 3 };
            for (int k : order)
            {
                const glm::vec3& p = v[faces[f][k]];
                d.insert(d.end(), { p.x, p.y, p.z, col.r, col.g, col.b });
            }
        }
    }
}

namespace ModelFactory
{
Model* createBoxModel(const glm::vec3& color)
{
    std::vector<float> d;
    addBox(d, glm::vec3(0.0f), glm::vec3(1.0f), color);   // unit cube, the size is given by the scale of the instance
    return makeModel(d);
}

Model* createGrassModel()
{
    // a tuft of 5 thin blades, dark at the bottom and light at the top
    std::vector<float> d;
    const glm::vec3 bottom(0.10f, 0.32f, 0.08f), top(0.50f, 0.78f, 0.28f);
    for (int i = 0; i < 5; ++i)
    {
        const float angle = 2.0f * PI * i / 5.0f;
        const glm::vec3 side(std::cos(angle) * 0.03f, 0.0f, std::sin(angle) * 0.03f);
        const glm::vec3 base(std::cos(angle + 1.0f) * 0.06f, 0.0f, std::sin(angle + 1.0f) * 0.06f);
        const glm::vec3 tip = base * 2.5f + glm::vec3(0.0f, 0.35f + 0.05f * (i % 3), 0.0f);
        const glm::vec3 a = base - side, b = base + side;
        d.insert(d.end(), { a.x, a.y, a.z, bottom.r, bottom.g, bottom.b,
                            b.x, b.y, b.z, bottom.r, bottom.g, bottom.b,
                            tip.x, tip.y, tip.z, top.r, top.g, top.b });
    }
    return makeModel(d);
}

Model* createLocomotiveModel()
{
    // front of the locomotive = +Z (the direction of the movement), wheels stand on y = 0
    std::vector<float> d;
    const glm::vec3 red(0.75f, 0.12f, 0.10f), black(0.12f, 0.12f, 0.14f), gold(0.85f, 0.65f, 0.20f);
    addBox(d, glm::vec3(0.0f, 0.42f, 0.0f), glm::vec3(1.3f, 0.25f, 2.8f), black);       // chassis
    addBox(d, glm::vec3(0.0f, 0.90f, 0.45f), glm::vec3(0.95f, 0.75f, 1.6f), red);       // boiler
    addBox(d, glm::vec3(0.0f, 1.10f, -0.75f), glm::vec3(1.25f, 1.15f, 1.1f), red);      // cab
    addBox(d, glm::vec3(0.0f, 1.72f, -0.75f), glm::vec3(1.4f, 0.1f, 1.3f), black);      // roof
    addBox(d, glm::vec3(0.0f, 1.50f, 0.95f), glm::vec3(0.25f, 0.55f, 0.25f), black);    // chimney
    addBox(d, glm::vec3(0.0f, 0.90f, 1.27f), glm::vec3(0.5f, 0.5f, 0.05f), gold);       // front plate
    for (float z : { -0.9f, 0.0f, 0.9f })
        for (float x : { -0.62f, 0.62f })
            addBox(d, glm::vec3(x, 0.28f, z), glm::vec3(0.12f, 0.56f, 0.56f), black);   // wheels
    return makeModel(d);
}

Model* createWagonModel(const glm::vec3& color)
{
    std::vector<float> d;
    const glm::vec3 black(0.12f, 0.12f, 0.14f);
    addBox(d, glm::vec3(0.0f, 0.42f, 0.0f), glm::vec3(1.3f, 0.25f, 2.6f), black);
    addBox(d, glm::vec3(0.0f, 1.05f, 0.0f), glm::vec3(1.25f, 1.0f, 2.5f), color);
    addBox(d, glm::vec3(0.0f, 1.60f, 0.0f), glm::vec3(1.35f, 0.1f, 2.6f), color * 0.6f);
    for (float z : { -0.8f, 0.8f })
        for (float x : { -0.62f, 0.62f })
            addBox(d, glm::vec3(x, 0.28f, z), glm::vec3(0.12f, 0.56f, 0.56f), black);
    return makeModel(d);
}
}
