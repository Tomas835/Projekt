/**
 * @file ApplicationBezier.cpp
 *
 * @brief Application - Bezier scene: train on a Bezier spline, one cubic Bezier curve, instanced forest and grass
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#include "Application.h"
#include "ResourceIds.h"
#include <cmath>
#include <iostream>
#include <random>

namespace
{
    constexpr float SLEEPER_STEP = 0.6f;    // distance of the sleepers (and length of the rail pieces) in meters
    constexpr float RAIL_GAUGE = 0.55f;     // half of the distance between the rails
    constexpr float CONTROL_POINT_SPEED = 4.0f;

    // Box from the point a to the point b (rail piece, line between a joint and its handle)
    glm::mat4 boxBetween(const glm::vec3& a, const glm::vec3& b, float width, float height)
    {
        const glm::vec3 direction = b - a;
        return frameMatrix(0.5f * (a + b), direction)
            * glm::scale(glm::mat4(1.0f), glm::vec3(width, height, glm::length(direction) + 0.02f));
    }

    glm::vec3 rightOf(const glm::vec3& tangent)
    {
        return glm::vec3(frameMatrix(glm::vec3(0.0f), tangent)[0]);   // local X axis of the frame
    }

    const char* continuityName(Continuity c)
    {
        return c == Continuity::C0 ? "C0" : c == Continuity::G1 ? "G1" : "C1";
    }
}

void Application::createBezierScene()
{
    Scene* scene = new Scene("Bezier spline - train, instanced forest");
    scene->setClearColor(glm::vec3(0.55f, 0.70f, 0.90f));
    scene->setSkybox(skybox);
    {
        const glm::vec3 eye(0.0f, 14.0f, 48.0f);
        const glm::vec3 dir = glm::normalize(glm::vec3(0.0f) - eye);
        scene->setCameraStart(eye, std::atan2(dir.z, dir.x), std::acos(dir.y), 10.0f);
    }

    // ground: one big plane with the repeated grass texture
    scene->add(models[GRASS_PLANE], texturedProgram, makeComposite({ std::make_shared<Scale>(150.0f) }), textures[TEX_GRASS])
        .setKind(ObjectKind::Background).setLabel("ground");

    // --- 2) closed Bezier spline: 4 cubic segments = 12 control points (joints 0, 3, 6, 9), starts as C1 ---
    track = std::make_shared<BezierSpline>(std::vector<glm::vec3>{
        { 28.0f, 0.0f,   0.0f }, { 28.0f, 0.0f, -14.0f }, { 14.0f, 0.0f, -30.0f },
        {  0.0f, 0.0f, -30.0f }, {-14.0f, 0.0f, -30.0f }, {-30.0f, 0.0f, -12.0f },
        {-30.0f, 0.0f,   0.0f }, {-30.0f, 0.0f,  12.0f }, {-12.0f, 0.0f,  22.0f },
        {  0.0f, 0.0f,  22.0f }, { 12.0f, 0.0f,  22.0f }, { 28.0f, 0.0f,  14.0f } }, true);

    // --- 1) one cubic Bezier curve given by 4 control points (in the air, the model goes there and back) ---
    cubic = std::make_shared<BezierSpline>(std::vector<glm::vec3>{
        { -32.0f, 1.0f, 30.0f }, { -28.0f, 9.0f, 20.0f }, { -14.0f, 7.0f, 42.0f }, { -10.0f, 1.5f, 30.0f } }, false);

    // train = locomotive + 2 wagons, the wagons are a few meters behind (offset along the arc length)
    scene->add(models[LOCOMOTIVE], basicProgram, std::make_shared<BezierMotion>(track, 6.0f, 0.0f, 1.0f, 0.24f)).setLabel("locomotive");
    scene->add(models[WAGON_BLUE], basicProgram, std::make_shared<BezierMotion>(track, 6.0f, 3.1f, 1.0f, 0.24f)).setLabel("wagon");
    scene->add(models[WAGON_GREEN], basicProgram, std::make_shared<BezierMotion>(track, 6.0f, 6.0f, 1.0f, 0.24f)).setLabel("wagon");
    scene->add(models[LOCOMOTIVE], basicProgram, std::make_shared<BezierMotion>(cubic, 5.0f, 0.0f, 0.5f, 0.0f)).setLabel("small locomotive");

    // control points: yellow balls = joints (on the curve), blue balls = handles; they follow the spline points
    for (BezierSplinePtr spline : { track, cubic })
    {
        BezierSpline* s = spline.get();
        for (int i = 0; i < s->pointCount(); ++i)
        {
            const bool joint = s->isJoint(i);
            DrawableObject& ball = scene->add(models[joint ? LIGHT_MARKER : FIREFLY_BLUE], basicProgram, makeComposite({
                std::make_shared<DynamicTranslate>([s, i](float) { return s->getPoint(i); }),
                std::make_shared<Scale>(joint ? 0.4f : 0.3f) }));
            ball.setKind(ObjectKind::ControlPoint).setLabel("control point " + std::to_string(i));
            controlLinks.push_back({ ball.getId(), s, i });
        }
    }

    // --- 4) instancing: 10 000 trees (4 models, 2 500 each) + 40 000 tufts of grass = 5 draw calls ---
    std::mt19937 rng(11);
    auto random = [&rng](float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng); };
    const ModelId treeModels[4] = { INST_CONIFER_DARK, INST_CONIFER_LIGHT, INST_ROUND_MID, INST_ROUND_LIGHT };
    for (ModelId id : treeModels)
    {
        std::vector<glm::mat4> matrices;
        while (matrices.size() < 2500)
        {
            const float x = random(-145.0f, 145.0f), z = random(-145.0f, 145.0f);
            if (x * x + z * z < 55.0f * 55.0f) continue;                // clearing for the track
            glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.0f, z));
            m = glm::rotate(m, random(0.0f, 2.0f * PI), glm::vec3(0, 1, 0));
            matrices.push_back(glm::scale(m, glm::vec3(random(0.8f, 1.9f))));
        }
        InstancedObject* trees = new InstancedObject(models[id], instancedProgram);
        trees->setMatrices(matrices);
        instancedObjects.push_back(trees);
        scene->addInstanced(trees);
    }
    {
        std::vector<glm::mat4> matrices;
        for (int i = 0; i < 40000; ++i)
        {
            glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(random(-60.0f, 60.0f), 0.0f, random(-60.0f, 60.0f)));
            m = glm::rotate(m, random(0.0f, 2.0f * PI), glm::vec3(0, 1, 0));
            matrices.push_back(glm::scale(m, glm::vec3(random(0.7f, 1.4f))));
        }
        InstancedObject* grass = new InstancedObject(models[INST_GRASS], instancedProgram);
        grass->setMatrices(matrices);
        instancedObjects.push_back(grass);
        scene->addInstanced(grass);
    }

    // track (sleepers + rails), lines to the handles and points of the cubic curve - also instanced,
    // the matrices are computed in rebuildTrack() and computed again whenever a control point moves
    sleepers = new InstancedObject(models[INST_SLEEPER], instancedProgram);
    rails = new InstancedObject(models[INST_RAIL], instancedProgram);
    handleLines = new InstancedObject(models[INST_HANDLE_LINE], instancedProgram);
    curveDots = new InstancedObject(models[INST_CURVE_DOT], instancedProgram);
    for (InstancedObject* object : { sleepers, rails, handleLines, curveDots })
    {
        instancedObjects.push_back(object);
        scene->addInstanced(object);
    }
    rebuildTrack();

    bezierScene = static_cast<int>(scenes.size());
    scenes.push_back(scene);
    std::cout << "Bezier scene: 10000 trees + 40000 grass tufts drawn with instancing" << std::endl;
}

// Computes the instance matrices of the track from the current control points (only after a change).
void Application::rebuildTrack()
{
    if (!track || (track->getVersion() == trackVersion && cubic->getVersion() == cubicVersion)) return;
    trackVersion = track->getVersion();
    cubicVersion = cubic->getVersion();

    std::vector<glm::mat4> sleeperMatrices, railMatrices, lineMatrices, dotMatrices;
    const float length = track->length();
    for (float s = 0.0f; s < length; s += SLEEPER_STEP)
    {
        const float u0 = track->parameterAtDistance(s);
        const float u1 = track->parameterAtDistance(std::min(s + SLEEPER_STEP, length));
        const glm::vec3 p0 = track->position(u0), p1 = track->position(u1);
        const glm::vec3 t0 = track->tangent(u0), t1 = track->tangent(u1);

        // sleeper across the track, turned by the tangent vector (derivative) of the curve
        sleeperMatrices.push_back(frameMatrix(p0 + glm::vec3(0.0f, 0.06f, 0.0f), t0)
            * glm::scale(glm::mat4(1.0f), glm::vec3(2.0f, 0.12f, 0.25f)));
        // two rails: pieces between this and the next sleeper, shifted left / right
        for (float side : { -RAIL_GAUGE, RAIL_GAUGE })
        {
            const glm::vec3 a = p0 + rightOf(t0) * side + glm::vec3(0.0f, 0.18f, 0.0f);
            const glm::vec3 b = p1 + rightOf(t1) * side + glm::vec3(0.0f, 0.18f, 0.0f);
            railMatrices.push_back(boxBetween(a, b, 0.1f, 0.12f));
        }
    }

    // lines joint - handle (shows the continuity: C1 / G1 = both handles on one line)
    for (const BezierSplinePtr& spline : { track, cubic })
        for (int i = 0; i < spline->pointCount(); ++i)
            if (!spline->isJoint(i))
            {
                const int joint = (i % 3 == 1) ? i - 1 : i + 1;
                lineMatrices.push_back(boxBetween(spline->getPoint(joint), spline->getPoint(i), 0.06f, 0.06f));
            }

    // the cubic curve itself as small balls
    for (int i = 0; i <= 60; ++i)
    {
        const glm::vec3 p = cubic->position(static_cast<float>(i) / 60.0f);
        dotMatrices.push_back(glm::scale(glm::translate(glm::mat4(1.0f), p), glm::vec3(0.1f)));
    }

    sleepers->setMatrices(sleeperMatrices);
    rails->setMatrices(railMatrices);
    handleLines->setMatrices(lineMatrices);
    curveDots->setMatrices(dotMatrices);
}

// Selected control point (click in the mode I) is moved with the arrows (X, Z) and Page Up / Page Down (Y).
void Application::moveControlPoint(float deltaTime)
{
    if (activeScene != bezierScene || selectedId == 0) return;
    for (const ControlLink& link : controlLinks)
    {
        if (link.objectId != selectedId) continue;
        glm::vec3 move(0.0f);
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) move.x -= 1.0f;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) move.x += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) move.z -= 1.0f;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) move.z += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_PAGE_UP) == GLFW_PRESS) move.y += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_PAGE_DOWN) == GLFW_PRESS) move.y -= 1.0f;
        if (move != glm::vec3(0.0f))
            link.spline->setPoint(link.index, link.spline->getPoint(link.index) + move * CONTROL_POINT_SPEED * deltaTime);
        return;
    }
}

// O: continuity at the joints C1 -> G1 -> C0 -> C1
void Application::cycleContinuity()
{
    if (!track) return;
    const Continuity next = track->getContinuity() == Continuity::C1 ? Continuity::G1
        : track->getContinuity() == Continuity::G1 ? Continuity::C0 : Continuity::C1;
    track->setContinuity(next);
    cubic->setContinuity(next);
    std::cout << "Continuity: " << continuityName(next) << std::endl;
    updateTitle();
}

// P: the train moves with a constant speed (arc length) / the parameter t grows uniformly
void Application::toggleSpeedMode()
{
    if (!track) return;
    const bool uniform = !track->hasUniformSpeed();
    track->setUniformSpeed(uniform);
    cubic->setUniformSpeed(uniform);
    std::cout << (uniform ? "Speed: constant (arc length)" : "Speed: parameter t (depends on |B'(t)|)") << std::endl;
    updateTitle();
}

std::string Application::bezierTitle() const
{
    if (!track || activeScene != bezierScene) return "";
    return std::string(" | continuity [O]: ") + continuityName(track->getContinuity())
        + (track->hasUniformSpeed() ? " | speed [P]: constant" : " | speed [P]: parameter t")
        + " | move point: arrows, PgUp/PgDn";
}
