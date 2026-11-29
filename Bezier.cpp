/**
 * @file Bezier.cpp
 *
 * @brief Bezier spline made of cubic Bezier segments + transformation that moves a model along it
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#include "Bezier.h"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr int SAMPLES_PER_SEGMENT = 64;   // precision of the arc length table
}

BezierSpline::BezierSpline(const std::vector<glm::vec3>& controlPoints, bool closed)
    : points(controlPoints), closed(closed)
{
    rebuildLengthTable();
}

int BezierSpline::segmentCount() const
{
    return closed ? pointCount() / 3 : (pointCount() - 1) / 3;
}

int BezierSpline::wrap(int index) const
{
    const int n = pointCount();
    return closed ? ((index % n) + n) % n : std::clamp(index, 0, n - 1);
}

bool BezierSpline::exists(int index) const
{
    return closed || (index >= 0 && index < pointCount());
}

void BezierSpline::segmentAt(float u, int& segment, float& t) const
{
    const int n = segmentCount();
    u = std::clamp(u, 0.0f, static_cast<float>(n));
    segment = std::min(static_cast<int>(u), n - 1);
    t = u - static_cast<float>(segment);
}

glm::vec3 BezierSpline::position(float u) const
{
    int s; float t;
    segmentAt(u, s, t);
    const glm::vec3& p0 = getPoint(3 * s);
    const glm::vec3& p1 = getPoint(3 * s + 1);
    const glm::vec3& p2 = getPoint(3 * s + 2);
    const glm::vec3& p3 = getPoint(3 * s + 3);
    const float a = 1.0f - t;
    return a * a * a * p0 + 3.0f * a * a * t * p1 + 3.0f * a * t * t * p2 + t * t * t * p3;
}

glm::vec3 BezierSpline::tangent(float u) const
{
    int s; float t;
    segmentAt(u, s, t);
    const glm::vec3& p0 = getPoint(3 * s);
    const glm::vec3& p1 = getPoint(3 * s + 1);
    const glm::vec3& p2 = getPoint(3 * s + 2);
    const glm::vec3& p3 = getPoint(3 * s + 3);
    const float a = 1.0f - t;
    return 3.0f * (a * a * (p1 - p0) + 2.0f * a * t * (p2 - p1) + t * t * (p3 - p2));
}

void BezierSpline::setPoint(int index, const glm::vec3& newPosition)
{
    index = wrap(index);
    const glm::vec3 delta = newPosition - points[index];
    points[index] = newPosition;

    if (isJoint(index))
    {
        // a joint takes both its handles with it - the shape around the joint stays the same
        if (exists(index - 1)) points[wrap(index - 1)] += delta;
        if (exists(index + 1)) points[wrap(index + 1)] += delta;
    }
    else
    {
        // a handle: the handle on the other side of the same joint is adjusted (G1 / C1)
        const int joint = (index % 3 == 1) ? index - 1 : index + 1;
        keepContinuity(joint, index);
    }
    ++version;
    rebuildLengthTable();
}

void BezierSpline::keepContinuity(int joint, int movedHandle)
{
    const int opposite = joint + (joint - movedHandle);           // handle on the other side of the joint
    if (!exists(joint) || !exists(opposite) || continuity == Continuity::C0) return;

    const glm::vec3 j = getPoint(joint);
    const glm::vec3 h = getPoint(movedHandle);
    glm::vec3& o = points[wrap(opposite)];
    if (continuity == Continuity::C1)
    {
        o = 2.0f * j - h;                                          // mirrored: same direction and same length
    }
    else
    {
        const float oldLength = glm::length(o - j);                // G1: same direction, own length
        const glm::vec3 direction = j - h;
        if (glm::length(direction) > 1e-5f) o = j + glm::normalize(direction) * oldLength;
    }
}

void BezierSpline::setContinuity(Continuity newContinuity)
{
    continuity = newContinuity;
    // apply the rule to every joint (the outgoing handle stays, the incoming one is adjusted)
    for (int joint = 0; joint < pointCount(); joint += 3)
        if (exists(joint - 1) && exists(joint + 1))
            keepContinuity(joint, joint + 1);
    ++version;
    rebuildLengthTable();
}

void BezierSpline::rebuildLengthTable()
{
    sampleDistance.clear();
    sampleParameter.clear();
    const int count = segmentCount() * SAMPLES_PER_SEGMENT;
    glm::vec3 previous = position(0.0f);
    float distance = 0.0f;
    for (int i = 0; i <= count; ++i)
    {
        const float u = static_cast<float>(i) / SAMPLES_PER_SEGMENT;
        const glm::vec3 p = position(u);
        distance += glm::length(p - previous);
        previous = p;
        sampleDistance.push_back(distance);
        sampleParameter.push_back(u);
    }
    totalLength = distance;
}

float BezierSpline::parameterAtDistance(float distance) const
{
    if (sampleDistance.size() < 2 || totalLength <= 0.0f) return 0.0f;
    distance = std::clamp(distance, 0.0f, totalLength);
    // binary search of the sample, then linear interpolation between two samples
    const auto it = std::lower_bound(sampleDistance.begin(), sampleDistance.end(), distance);
    const size_t i = std::clamp(static_cast<size_t>(it - sampleDistance.begin()), size_t(1), sampleDistance.size() - 1);
    const float d0 = sampleDistance[i - 1], d1 = sampleDistance[i];
    const float k = d1 > d0 ? (distance - d0) / (d1 - d0) : 0.0f;
    return sampleParameter[i - 1] + k * (sampleParameter[i] - sampleParameter[i - 1]);
}

glm::mat4 frameMatrix(const glm::vec3& position, const glm::vec3& tangent)
{
    const glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
    glm::vec3 forward = glm::length(tangent) > 1e-6f ? glm::normalize(tangent) : glm::vec3(0.0f, 0.0f, 1.0f);
    glm::vec3 right = glm::cross(worldUp, forward);
    if (glm::length(right) < 1e-4f) right = glm::vec3(1.0f, 0.0f, 0.0f);   // tangent points straight up / down
    right = glm::normalize(right);
    const glm::vec3 up = glm::cross(forward, right);

    glm::mat4 m(1.0f);
    m[0] = glm::vec4(right, 0.0f);       // local X
    m[1] = glm::vec4(up, 0.0f);          // local Y
    m[2] = glm::vec4(forward, 0.0f);     // local Z = direction of the movement
    m[3] = glm::vec4(position, 1.0f);
    return m;
}

BezierMotion::BezierMotion(BezierSplinePtr spline, float speed, float offset, float scale, float lift)
    : spline(std::move(spline)), speed(speed), offset(offset), scale(scale), lift(lift) {}

glm::mat4 BezierMotion::matrix(float time) const
{
    const float length = spline->length();
    const int segments = spline->segmentCount();
    if (length <= 0.0f || segments == 0) return glm::mat4(1.0f);

    float u = 0.0f;
    bool backwards = false;
    if (spline->isClosed())
    {
        float s = std::fmod(speed * time - offset, length);          // travelled distance on the loop
        if (s < 0.0f) s += length;
        // uniform speed: distance -> parameter from the table; otherwise the parameter grows uniformly
        u = spline->hasUniformSpeed() ? spline->parameterAtDistance(s) : s / length * segments;
    }
    else
    {
        const float x = std::fmod(std::max(0.0f, speed * time - offset) / length, 2.0f);   // 0..2: there and back
        const float p = x <= 1.0f ? x : 2.0f - x;
        backwards = x > 1.0f;
        u = spline->hasUniformSpeed() ? spline->parameterAtDistance(p * length) : p * segments;
    }

    glm::vec3 direction = spline->tangent(u);                         // derivative = direction of the movement
    if (backwards) direction = -direction;
    const glm::vec3 position = spline->position(u) + glm::vec3(0.0f, lift, 0.0f);
    return frameMatrix(position, direction) * glm::scale(glm::mat4(1.0f), glm::vec3(scale));
}
