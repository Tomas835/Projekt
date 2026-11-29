/**
 * @file Bezier.h
 *
 * @brief Bezier spline made of cubic Bezier segments + transformation that moves a model along it
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#pragma once
#include "Transform.h"
#include <memory>
#include <vector>

// Continuity at the joints of two neighbouring segments
enum class Continuity
{
    C0,   // the segments only touch (a sharp corner is possible)
    G1,   // the handles are collinear: the same direction of the tangent, the length can differ
    C1    // the handles are mirrored: the same tangent vector (direction and length)
};

// Bezier spline = cubic Bezier segments that follow each other.
// Control points: P0 P1 P2 P3 P4 P5 P6 ... - every 3rd point (0, 3, 6, ...) is a JOINT on the curve,
// the points between them are HANDLES. Segment k uses the points 3k, 3k+1, 3k+2, 3k+3.
// Open spline: 3n + 1 points (one cubic curve = 4 points). Closed spline: 3n points, the last segment
// ends in the point 0 again.
// The parameter u goes from 0 to segmentCount(): segment = floor(u), local t = u - segment.
class BezierSpline
{
public:
    BezierSpline(const std::vector<glm::vec3>& controlPoints, bool closed);

    int pointCount() const { return static_cast<int>(points.size()); }
    int segmentCount() const;
    bool isClosed() const { return closed; }
    bool isJoint(int index) const { return index % 3 == 0; }

    const glm::vec3& getPoint(int index) const { return points[wrap(index)]; }
    void setPoint(int index, const glm::vec3& position);   // moves the point and keeps the chosen continuity

    // B(t) = (1-t)^3 P0 + 3(1-t)^2 t P1 + 3(1-t) t^2 P2 + t^3 P3
    glm::vec3 position(float u) const;
    // B'(t) = 3 [ (1-t)^2 (P1-P0) + 2(1-t) t (P2-P1) + t^2 (P3-P2) ]  - tangent vector
    glm::vec3 tangent(float u) const;

    // Arc length - the curve is sampled into a table, so the model can move with a constant speed
    float length() const { return totalLength; }
    float parameterAtDistance(float distance) const;

    void setContinuity(Continuity newContinuity);
    Continuity getContinuity() const { return continuity; }

    // true = constant speed (arc length), false = the parameter t grows uniformly (the speed depends on |B'(t)|)
    void setUniformSpeed(bool enabled) { uniformSpeed = enabled; }
    bool hasUniformSpeed() const { return uniformSpeed; }

    unsigned getVersion() const { return version; }   // grows with every change (the track is then rebuilt)

private:
    int wrap(int index) const;
    bool exists(int index) const;                       // an open spline has no point before 0 / after the last one
    void segmentAt(float u, int& segment, float& t) const;
    void keepContinuity(int joint, int movedHandle);    // adjusts the opposite handle of the joint
    void rebuildLengthTable();

    std::vector<glm::vec3> points;
    bool closed;
    Continuity continuity = Continuity::C1;
    bool uniformSpeed = true;
    unsigned version = 0;

    std::vector<float> sampleDistance;                  // arc length at the sample i
    std::vector<float> sampleParameter;                 // parameter u at the sample i
    float totalLength = 0.0f;
};

using BezierSplinePtr = std::shared_ptr<BezierSpline>;

// Model matrix of an object standing at "position" and looking (local +Z) in the direction "tangent",
// local +Y points up as much as possible: columns = (right, up, forward, position).
glm::mat4 frameMatrix(const glm::vec3& position, const glm::vec3& tangent);

// Dynamic transformation: the model moves along the Bezier spline and turns in the direction of the tangent.
// Closed spline: the model goes round and round. Open spline (e.g. one cubic curve): there and back.
// "offset" = distance behind the start (the wagons of the train), "lift" = height above the curve.
class BezierMotion : public Transform
{
public:
    BezierMotion(BezierSplinePtr spline, float speed, float offset = 0.0f, float scale = 1.0f, float lift = 0.0f);
    glm::mat4 matrix(float time) const override;

private:
    BezierSplinePtr spline;
    float speed;    // meters per second
    float offset;
    float scale;
    float lift;
};
