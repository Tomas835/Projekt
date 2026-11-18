#pragma once
#include "DrawableObject.h"
#include "Skybox.h"
#include <glm/glm.hpp>
#include <functional>
#include <set>
#include <string>
#include <vector>

// A model that the user can insert into the scene (V mode) or send along a line (M mode).
// yOffset lifts models whose origin is in the centre (ball) so that they stand on the clicked point.
struct Spawnable
{
    std::string name;
    Model* model;
    ShaderProgram* program;
    Texture* texture;
    float scale;
    float yOffset;
};

class Scene
{
public:
    explicit Scene(const std::string& name);

    DrawableObject& add(Model* model, ShaderProgram* program, TransformPtr transform = nullptr, Texture* texture = nullptr);
    void draw(float time) const;   // skybox first (if the scene has one), then all objects

    // --- Picking: every object has a unique id (1, 2, 3, ...), which is written into the stencil buffer ---
    DrawableObject* find(unsigned int id);
    bool remove(unsigned int id);                    // deletes the object, its id can be used again
    bool hasFreeId() const;                          // is there an id (1..255) for another pickable object?
    void drawOutline(unsigned int id, ShaderProgram* outlineProgram, float time, float grow) const;
    size_t objectCount() const;

    // Models the user can insert (V) or send along a line (M) in this scene; empty = the scene cannot be edited.
    void addSpawnable(const Spawnable& item);
    const std::vector<Spawnable>& getPalette() const;

    // Optional skybox (borrowed) - drawn behind everything else
    void setSkybox(Skybox* newSkybox);
    const std::string& getName() const;

    void setCameraStart(const glm::vec3& eye, float fi, float alpha, float moveSpeed);
    const glm::vec3& getCameraEye() const;
    float getCameraFi() const;
    float getCameraAlpha() const;
    float getMoveSpeed() const;

    void setLight(const glm::vec3& position, const glm::vec3& color = glm::vec3(1.0f));
    const glm::vec3& getLightPosition() const;
    const glm::vec3& getLightColor() const;

    // Moving light (firefly): the position is a function of time.
    // Attenuation = (constant, linear, quadratic) coefficients of 1 / (kc + kl * d + kq * d^2).
    void setLightPath(std::function<glm::vec3(float)> path);
    glm::vec3 getLightPosition(float time) const;   // path position if a path is set, otherwise the static position
    void setLightAttenuation(const glm::vec3& attenuation);
    const glm::vec3& getLightAttenuation() const;

    // Background (clear) color of the scene - e.g. almost black for the night forest
    void setClearColor(const glm::vec3& color);
    const glm::vec3& getClearColor() const;

    void setFreeLook(bool enabled);
    bool isFreeLook() const;

private:
    unsigned int allocateId();

    std::string name;
    std::vector<DrawableObject> objects;
    std::set<unsigned int> freeIds;                  // ids of deleted objects (reused first)
    unsigned int nextId;                             // next never used id
    std::vector<Spawnable> palette;
    Skybox* skybox;                                  // nullptr = no sky

    glm::vec3 cameraEye;
    float cameraFi;
    float cameraAlpha;
    float moveSpeed;
    glm::vec3 lightPosition;
    glm::vec3 lightColor;
    glm::vec3 lightAttenuation;                      // default (1, 0, 0) = no attenuation
    std::function<glm::vec3(float)> lightPath;       // optional light motion over time
    glm::vec3 clearColor;                            // background color
    bool freeLook;
};