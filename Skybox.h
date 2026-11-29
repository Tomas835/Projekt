/**
 * @file Transform.h
 *
 * @brief Transformations (Composite design pattern) - static, dynamic and composed
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

class Transform
{
public:
    virtual ~Transform() = default;
    virtual glm::mat4 matrix(float time) const = 0;
};

using TransformPtr = std::shared_ptr<Transform>;


class Translate : public Transform
{
public:
    explicit Translate(const glm::vec3& offset) : offset(offset) {}
    glm::mat4 matrix(float) const override { return glm::translate(glm::mat4(1.0f), offset); }
private:
    glm::vec3 offset;
};

class Rotate : public Transform
{
public:
    Rotate(float angle, const glm::vec3& axis) : angle(angle), axis(axis) {}
    glm::mat4 matrix(float) const override { return glm::rotate(glm::mat4(1.0f), angle, axis); }
private:
    float angle;
    glm::vec3 axis;
};

class Scale : public Transform
{
public:
    explicit Scale(const glm::vec3& factor) : factor(factor) {}
    explicit Scale(float factor) : factor(factor, factor, factor) {}
    glm::mat4 matrix(float) const override { return glm::scale(glm::mat4(1.0f), factor); }
private:
    glm::vec3 factor;
};


class DynamicRotate : public Transform
{
public:
    DynamicRotate(const glm::vec3& axis, float speed, float phase = 0.0f)
        : axis(axis), speed(speed), phase(phase) {}
    glm::mat4 matrix(float time) const override
    {
        return glm::rotate(glm::mat4(1.0f), phase + speed * time, axis);
    }
private:
    glm::vec3 axis;
    float speed;
    float phase;
};

class DynamicTranslate : public Transform
{
public:
    explicit DynamicTranslate(std::function<glm::vec3(float)> offset) : offset(std::move(offset)) {}
    glm::mat4 matrix(float time) const override { return glm::translate(glm::mat4(1.0f), offset(time)); }
private:
    std::function<glm::vec3(float)> offset;
};

class DynamicScale : public Transform
{
public:
    explicit DynamicScale(std::function<glm::vec3(float)> factor) : factor(std::move(factor)) {}
    glm::mat4 matrix(float time) const override { return glm::scale(glm::mat4(1.0f), factor(time)); }
private:
    std::function<glm::vec3(float)> factor;
};

// Movement of a model along the line segment A -> B described by the parametric equation of a line:
//     X(t) = A + t * (B - A),   t in <0, 1>
// t = 0 is the point A, t = 1 is the point B. The parameter grows with the time, so the model goes from A to B
// and then back (t goes 0 -> 1 -> 0 ...). The model turns to the direction of the movement (it looks to +Z).
class LineMotion : public Transform
{
public:
    LineMotion(const glm::vec3& a, const glm::vec3& b, float speed, float startTime, float scale)
        : a(a), b(b), speed(speed), startTime(startTime), scale(scale) {}

    // parameter t in <0, 1> at the given time (triangle wave: 0 -> 1 -> 0 -> ...)
    float parameter(float time) const
    {
        const float length = glm::length(b - a);
        if (length < 1e-4f) return 0.0f;
        const float u = std::fmod(std::max(0.0f, time - startTime) * speed / length, 2.0f);   // 0..2
        return u <= 1.0f ? u : 2.0f - u;
    }

    glm::vec3 position(float time) const { return a + parameter(time) * (b - a); }

    glm::mat4 matrix(float time) const override
    {
        const float length = glm::length(b - a);
        const bool forward = length < 1e-4f || std::fmod(std::max(0.0f, time - startTime) * speed / length, 2.0f) <= 1.0f;
        const glm::vec3 direction = forward ? (b - a) : (a - b);
        const float yaw = std::atan2(direction.x, direction.z);   // rotation around Y that turns +Z to the direction
        glm::mat4 m = glm::translate(glm::mat4(1.0f), position(time));
        m = glm::rotate(m, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
        return glm::scale(m, glm::vec3(scale));
    }

private:
    glm::vec3 a, b;
    float speed;       // meters per second
    float startTime;   // time of the creation (t = 0 there)
    float scale;
};

class TransformComposite : public Transform
{
public:
    TransformComposite& add(TransformPtr child)
    {
        children.push_back(std::move(child));
        return *this;
    }

    void clear() { children.clear(); }

    void swap(size_t a, size_t b)
    {
        if (a < children.size() && b < children.size())
            std::swap(children[a], children[b]);
    }

    glm::mat4 matrix(float time) const override
    {
        glm::mat4 result(1.0f);
        for (const TransformPtr& child : children)
            result *= child->matrix(time);
        return result;
    }

private:
    std::vector<TransformPtr> children;
};

using CompositePtr = std::shared_ptr<TransformComposite>;

inline CompositePtr makeComposite(std::initializer_list<TransformPtr> parts)
{
    auto composite = std::make_shared<TransformComposite>();
    for (const TransformPtr& part : parts) composite->add(part);
    return composite;
}

// Placement of a model: translate * rotate (around Z / around Y) * uniform scale
inline TransformPtr place(float x, float y, float z, float scale, float tilt = 0.0f)
{
    return makeComposite({
        std::make_shared<Translate>(glm::vec3(x, y, z)),
        std::make_shared<Rotate>(tilt, glm::vec3(0, 0, 1)),
        std::make_shared<Scale>(scale)
        });
}

inline TransformPtr placeY(float x, float y, float z, float scale, float yaw)
{
    return makeComposite({
        std::make_shared<Translate>(glm::vec3(x, y, z)),
        std::make_shared<Rotate>(yaw, glm::vec3(0, 1, 0)),
        std::make_shared<Scale>(scale)
        });
}
