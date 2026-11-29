/**
 * @file Scene.cpp
 *
 * @brief Scene - objects, lights and camera start of one scene
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#include "Scene.h"

namespace
{
    constexpr float PI = 3.14159265358979323846f;
}

Scene::Scene(const std::string& name)
    : name(name), nextId(1), skybox(nullptr), cameraEye(0.0f, 0.0f, 1.75f), cameraFi(-PI / 2.0f), cameraAlpha(PI / 2.0f), moveSpeed(1.5f),
    lightPosition(0.0f), lightColor(1.0f), lightAttenuation(1.0f, 0.0f, 0.0f), clearColor(0.035f, 0.045f, 0.08f), ambient(0.012f, 0.016f, 0.035f), crosshair(false), freeLook(false) {}

DrawableObject& Scene::add(Model* model, ShaderProgram* program, TransformPtr transform, Texture* texture)
{
    objects.emplace_back(model, program, std::move(transform), texture);
    objects.back().setId(allocateId());
    return objects.back();
}

void Scene::draw(float time) const
{
    // the sky must not leave any id in the stencil buffer (0 = "nothing", same as after glClear)
    glStencilFunc(GL_ALWAYS, 0, 0xFF);
    if (skybox) skybox->draw();      // the sky is drawn first, without writing depth
    for (const DrawableObject& object : objects)
        object.draw(time);

    glStencilFunc(GL_ALWAYS, 0, 0xFF);   // the instances (trees, grass, track) cannot be picked
    for (const InstancedObject* object : instanced)
        object->draw();
}

void Scene::addInstanced(InstancedObject* object)
{
    instanced.push_back(object);
}

// Unique ids: the smallest free id of a deleted object first, then 1, 2, 3, ... Only 255 ids fit into the 8-bit stencil
// buffer; a scene object that gets a higher id is still drawn, it just cannot be picked (draw() writes 0 for it).
unsigned int Scene::allocateId()
{
    if (!freeIds.empty())
    {
        const unsigned int id = *freeIds.begin();
        freeIds.erase(freeIds.begin());
        return id;
    }
    return nextId++;
}

bool Scene::hasFreeId() const
{
    return !freeIds.empty() || nextId <= 255;
}

DrawableObject* Scene::find(unsigned int id)
{
    for (DrawableObject& object : objects)
        if (object.getId() == id) return &object;
    return nullptr;
}

bool Scene::remove(unsigned int id)
{
    for (auto it = objects.begin(); it != objects.end(); ++it)
    {
        if (it->getId() == id)
        {
            objects.erase(it);
            if (id <= 255) freeIds.insert(id);
            return true;
        }
    }
    return false;
}

void Scene::drawOutline(unsigned int id, ShaderProgram* outlineProgram, float time, float grow) const
{
    for (const DrawableObject& object : objects)
        if (object.getId() == id) { object.drawOutline(outlineProgram, time, grow); return; }
}

size_t Scene::objectCount() const { return objects.size(); }
void Scene::addSpawnable(const Spawnable& item) { palette.push_back(item); }
const std::vector<Spawnable>& Scene::getPalette() const { return palette; }

void Scene::setSkybox(Skybox* newSkybox)
{
    skybox = newSkybox;
}

const std::string& Scene::getName() const
{
    return name;
}

void Scene::setCameraStart(const glm::vec3& eye, float fi, float alpha, float speed)
{
    cameraEye = eye;
    cameraFi = fi;
    cameraAlpha = alpha;
    moveSpeed = speed;
}

const glm::vec3& Scene::getCameraEye() const { return cameraEye; }
float Scene::getCameraFi() const { return cameraFi; }
float Scene::getCameraAlpha() const { return cameraAlpha; }
float Scene::getMoveSpeed() const { return moveSpeed; }
void Scene::setLight(const glm::vec3& position, const glm::vec3& color)
{
    lightPosition = position;
    lightColor = color;
}

const glm::vec3& Scene::getLightPosition() const { return lightPosition; }
const glm::vec3& Scene::getLightColor() const { return lightColor; }
void Scene::setLightPath(std::function<glm::vec3(float)> path) { lightPath = std::move(path); }
glm::vec3 Scene::getLightPosition(float time) const { return lightPath ? lightPath(time) : lightPosition; }
void Scene::setLightAttenuation(const glm::vec3& attenuation) { lightAttenuation = attenuation; }
const glm::vec3& Scene::getLightAttenuation() const { return lightAttenuation; }
void Scene::setClearColor(const glm::vec3& color) { clearColor = color; }
const glm::vec3& Scene::getClearColor() const { return clearColor; }
void Scene::setFreeLook(bool enabled) { freeLook = enabled; }
bool Scene::isFreeLook() const { return freeLook; }
int Scene::addLight(const Light& light)
{
    lights.push_back(light);
    return static_cast<int>(lights.size()) - 1;
}

std::vector<Light>& Scene::getLights() { return lights; }
const std::vector<Light>& Scene::getLights() const { return lights; }

Light* Scene::findLight(const std::string& tag)
{
    for (Light& light : lights)
        if (light.tag == tag) return &light;
    return nullptr;
}

void Scene::setAmbient(const glm::vec3& color) { ambient = color; }
const glm::vec3& Scene::getAmbient() const { return ambient; }
void Scene::setCrosshair(bool enabled) { crosshair = enabled; }
bool Scene::hasCrosshair() const { return crosshair; }
