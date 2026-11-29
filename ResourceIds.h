/**
 * @file ApplicationInteraction.cpp
 *
 * @brief Application - picking (stencil buffer), unProject, inserting / moving models and lights
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#include "Application.h"
#include "ResourceIds.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>   // glm::unProject

// =====================================================================================================================
// Interaction with the 3D scene
//   1) picking   - every object has a unique id; draw() writes it into the STENCIL buffer, a click reads it back
//   2) unProject - window coordinates (x, y) + depth from the depth buffer -> point in the world space
//   3) models    - insert a model at the clicked point, send a model along a line A -> B (parametric line)
// =====================================================================================================================
namespace
{
    constexpr float MOVING_SPEED = 1.5f;     // speed of the moving models in meters per second
    constexpr float OUTLINE_GROW = 1.05f;    // size of the highlight of the selected object
    constexpr float MIN_LINE_LENGTH = 0.3f;  // the points A and B must not be too close to each other
}

bool Application::keyTriggered(int key)
{
    static bool previous[GLFW_KEY_LAST + 1] = {};
    const bool pressed = glfwGetKey(window, key) == GLFW_PRESS;
    const bool triggered = pressed && !previous[key];
    previous[key] = pressed;
    return triggered;
}

// Free look = the cursor is hidden and the mouse rotates the camera all the time (as before).
// With the cursor mode (TAB) the cursor is visible and the camera is rotated only while the right button is held.
bool Application::mouseLookAlways() const
{
    return !scenes.empty() && scenes[activeScene]->isFreeLook() && !cursorMode;
}

void Application::applyCursorMode()
{
    glfwSetInputMode(window, GLFW_CURSOR, mouseLookAlways() ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    firstMouse = true;
    lookActive = false;
}

void Application::toggleCursorMode()
{
    if (!scenes[activeScene]->isFreeLook())
    {
        std::cout << "In this scene the cursor is always visible (right button = look around)." << std::endl;
        return;
    }
    cursorMode = !cursorMode;
    applyCursorMode();
    std::cout << (cursorMode ? "Cursor: visible (clicking; look around = right button)"
        : "Cursor: hidden (free mouse look)") << std::endl;
    updateTitle();
}

void Application::setMode(InteractionMode newMode)
{
    cancelPath();
    mode = newMode;
    // clicking needs the cursor, so a free look scene switches to the cursor mode automatically
    if (scenes[activeScene]->isFreeLook() && !cursorMode && !scenes[activeScene]->hasCrosshair())
    {
        cursorMode = true;
        applyCursorMode();
    }
    switch (mode)
    {
    case InteractionMode::Select: std::cout << "Mode: SELECT (click = select object, click on a moving model = delete)" << std::endl; break;
    case InteractionMode::Place:  std::cout << "Mode: PLACE (click = insert a model at the point under the cursor)" << std::endl; break;
    case InteractionMode::Path:   std::cout << "Mode: MOVING MODEL (click = point A, next click = point B)" << std::endl; break;
    }
    updateTitle();
}

void Application::cycleModel()
{
    const std::vector<Spawnable>& palette = scenes[activeScene]->getPalette();
    if (palette.empty())
    {
        std::cout << "This scene has no models to insert." << std::endl;
        return;
    }
    paletteIndex = (paletteIndex + 1) % static_cast<int>(palette.size());
    std::cout << "Model to insert: " << palette[paletteIndex].name << std::endl;
    updateTitle();
}

void Application::cancelPath()
{
    if (!hasPointA) return;
    if (pathScene >= 0 && pathScene < static_cast<int>(scenes.size())) scenes[pathScene]->remove(markerId);
    hasPointA = false;
    markerId = 0;
    pathScene = -1;
}

void Application::deleteSelected()
{
    Scene& scene = *scenes[activeScene];
    const DrawableObject* object = selectedId != 0 ? scene.find(selectedId) : nullptr;
    if (!object)
    {
        std::cout << "No object is selected (mode I, click on an object)." << std::endl;
        return;
    }
    if (object->getKind() == ObjectKind::Background || object->getKind() == ObjectKind::ControlPoint)
    {
        std::cout << "Object \"" << object->getLabel() << "\" (ID " << selectedId << ") cannot be deleted." << std::endl;
        return;
    }
    std::cout << "Deleted object ID " << selectedId << " (" << object->getLabel() << ")" << std::endl;
    scene.remove(selectedId);
    selectedId = 0;
    updateTitle();
}

// Called every frame right after the scene is drawn - the stencil and depth buffers describe what is on the screen.
void Application::handlePick()
{
    if (!pickPending) return;
    pickPending = false;

    int windowWidth = 0, windowHeight = 0;
    glfwGetWindowSize(window, &windowWidth, &windowHeight);
    if (windowWidth <= 0 || windowHeight <= 0 || framebufferWidth <= 0 || framebufferHeight <= 0) return;

    // Cursor position is in window coordinates with the origin in the top-left corner, OpenGL window coordinates
    // (glReadPixels, unProject) have the origin in the bottom-left corner -> the y axis is flipped. The framebuffer
    // can have more pixels than the window (high DPI display), so the position is also scaled.
    const float x = static_cast<float>(pickX * framebufferWidth / windowWidth);
    const float y = static_cast<float>(framebufferHeight) - static_cast<float>(pickY * framebufferHeight / windowHeight);
    const int pixelX = std::clamp(static_cast<int>(x), 0, framebufferWidth - 1);
    const int pixelY = std::clamp(static_cast<int>(y), 0, framebufferHeight - 1);

    // 1) PICKING: the stencil buffer holds the id of the nearest object under the pixel (0 = nothing)
    GLuint index = 0;
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(pixelX, pixelY, 1, 1, GL_STENCIL_INDEX, GL_UNSIGNED_INT, &index);

    // 2) UNPROJECT: the depth buffer holds the depth (0..1) of the same pixel; 1.0 = nothing was drawn (sky)
    GLfloat depth = 1.0f;
    glReadPixels(pixelX, pixelY, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &depth);
    const bool hit = depth < 1.0f;

    // glm::unProject(window, view, projection, viewport) does the inverse of the whole transformation chain:
    //   window (x, y, depth)  ->  NDC = ((x - vx) / w * 2 - 1, (y - vy) / h * 2 - 1, depth * 2 - 1)
    //   world = (P * V)^-1 * NDC, divided by its w component (perspective division in reverse)
    const glm::vec4 viewport(0.0f, 0.0f, static_cast<float>(framebufferWidth), static_cast<float>(framebufferHeight));
    const glm::vec3 world = glm::unProject(glm::vec3(x, y, depth), camera.getViewMatrix(), camera.getProjectionMatrix(), viewport);

    Scene& scene = *scenes[activeScene];
    switch (mode)
    {
    case InteractionMode::Select: pickSelect(scene, index, world); break;
    case InteractionMode::Place:  pickPlace(scene, hit, world); break;
    case InteractionMode::Path:   pickPath(scene, hit, world); break;
    }
    updateTitle();
}

// I mode: identification of the object under the cursor
void Application::pickSelect(Scene& scene, unsigned int index, const glm::vec3& world)
{
    if (index == 0)
    {
        selectedId = 0;
        std::cout << "Click: stencil = 0 -> no object (sky / background)" << std::endl;
        return;
    }
    DrawableObject* object = scene.find(index);
    if (!object)
    {
        selectedId = 0;
        return;
    }
    if (object->getKind() == ObjectKind::Marker) return;   // the marker of the point A is not an object to select

    std::printf("Click: stencil = %u -> object ID %u (%s), world coordinates [%.2f, %.2f, %.2f]\n",
        index, object->getId(), object->getLabel().c_str(), world.x, world.y, world.z);

    if (object->getKind() == ObjectKind::Moving && object->getLightIndex() >= 0)
    {
        // a firefly: it is caught (deleted) and its point light goes out
        const int lightIndex = object->getLightIndex();
        if (lightIndex < static_cast<int>(scene.getLights().size())) scene.getLights()[lightIndex].enabled = false;
        scene.remove(index);
        selectedId = 0;
        ++firefliesCaught;
        std::cout << "Firefly caught (ID " << index << ")! Its light went out. Fireflies: "
            << firefliesCaught << "/" << firefliesTotal << std::endl;
        if (firefliesCaught == firefliesTotal)
        {
            gameFinishTime = glfwGetTime();
            std::cout << "WIN! All fireflies are caught, time: "
                << static_cast<int>(gameFinishTime - gameStartTime) << " s" << std::endl;
        }
        return;
    }
    if (object->getKind() == ObjectKind::Moving)
    {
        // interaction with a moving model: it is hit and deleted
        ++hits;
        std::cout << "HIT! Moving model \"" << object->getLabel() << "\" (ID " << index << ") was deleted. Hits total: "
            << hits << std::endl;
        scene.remove(index);
        selectedId = 0;
        return;
    }
    selectedId = index;
}

// V mode: the model is inserted into the point under the cursor
void Application::pickPlace(Scene& scene, bool hit, const glm::vec3& world)
{
    const std::vector<Spawnable>& palette = scene.getPalette();
    if (palette.empty())
    {
        std::cout << "Models cannot be inserted in this scene (try classroom U, forest 3 or textures T)." << std::endl;
        return;
    }
    if (!hit)
    {
        std::cout << "Click outside the objects (sky) - nowhere to insert the model." << std::endl;
        return;
    }
    if (!scene.hasFreeId())
    {
        std::cout << "The scene already has 255 objects (8-bit stencil limit) - delete some (X)." << std::endl;
        return;
    }

    const Spawnable& item = palette[paletteIndex % palette.size()];
    const glm::vec3 eye = camera.getPosition();
    const float yaw = std::atan2(eye.x - world.x, eye.z - world.z);    // the model looks (+Z) to the camera
    DrawableObject& object = scene.add(item.model, item.program,
        placeY(world.x, world.y + item.yOffset, world.z, item.scale, yaw), item.texture);
    object.setKind(ObjectKind::Placed).setLabel(item.name);
    selectedId = object.getId();
    std::printf("Inserted model \"%s\" as object ID %u at [%.2f, %.2f, %.2f]\n",
        item.name.c_str(), object.getId(), world.x, world.y, world.z);
}

// M mode: the first click chooses the point A, the second the point B; the model then moves along the line
//     X(t) = A + t (B - A),  t in <0, 1>
void Application::pickPath(Scene& scene, bool hit, const glm::vec3& world)
{
    const std::vector<Spawnable>& palette = scene.getPalette();
    if (palette.empty())
    {
        std::cout << "Models cannot be inserted in this scene (try classroom U, forest 3 or textures T)." << std::endl;
        return;
    }
    if (!hit)
    {
        std::cout << "Click outside the objects (sky) - the point must lie on a surface." << std::endl;
        return;
    }

    if (!hasPointA)
    {
        if (!scene.hasFreeId())
        {
            std::cout << "The scene already has 255 objects (8-bit stencil limit) - delete some (X)." << std::endl;
            return;
        }
        pointA = world;
        hasPointA = true;
        pathScene = activeScene;
        DrawableObject& marker = scene.add(models[LIGHT_MARKER], basicProgram, makeComposite({
            std::make_shared<Translate>(world + glm::vec3(0.0f, 0.06f, 0.0f)),
            std::make_shared<Scale>(0.08f) }));
        marker.setKind(ObjectKind::Marker).setLabel("point A");
        markerId = marker.getId();
        std::printf("Point A: [%.2f, %.2f, %.2f] - now click the point B\n", world.x, world.y, world.z);
        return;
    }

    const glm::vec3 a = pointA;
    const glm::vec3 b = world;
    cancelPath();                                    // removes the marker (and frees its id)
    if (glm::distance(a, b) < MIN_LINE_LENGTH)
    {
        std::cout << "Points A and B are too close, choose the point A again." << std::endl;
        return;
    }

    const Spawnable& item = palette[paletteIndex % palette.size()];
    const glm::vec3 lift(0.0f, item.yOffset, 0.0f);
    auto motion = std::make_shared<LineMotion>(a + lift, b + lift, MOVING_SPEED, static_cast<float>(glfwGetTime()), item.scale);
    DrawableObject& object = scene.add(item.model, item.program, motion, item.texture);
    object.setKind(ObjectKind::Moving).setLabel(item.name + " (moving)");
    std::printf("Moving model \"%s\" (ID %u): A [%.2f, %.2f, %.2f] -> B [%.2f, %.2f, %.2f], length %.2f m. Click on it (mode I)!\n",
        item.name.c_str(), object.getId(), a.x, a.y, a.z, b.x, b.y, b.z, glm::distance(a, b));
}

// Highlight of the selected object: slightly bigger silhouette drawn where the stencil buffer does not hold its id
void Application::drawSelection(float time)
{
    if (selectedId == 0) return;
    Scene& scene = *scenes[activeScene];
    const DrawableObject* object = scene.find(selectedId);
    if (!object)
    {
        selectedId = 0;
        return;
    }
    if (object->getKind() == ObjectKind::Background || object->getKind() == ObjectKind::Marker) return;
    scene.drawOutline(selectedId, redProgram, time, OUTLINE_GROW);
}

void Application::printControls() const
{
    std::cout << "\n=== Scene interaction ===\n"
        << "  TAB      cursor / free look (in the game scene; right button = look around)\n"
        << "  I        SELECT mode: click = select object (ID from the stencil buffer), click on a moving model = delete\n"
        << "  V        PLACE mode: click = insert a model at the point under the cursor (unProject)\n"
        << "  M        MOVING MODEL mode: click = point A, click = point B, the model moves along the segment A-B\n"
        << "  N        next model to insert    X / Delete  delete selected object    C  cancel point A\n"
        << "  Scenes with inserting: U classroom, 3 forest, T textures, G game\n"
        << "  Bezier:  K = scene, click a control point (I) and move it with the arrows / PgUp / PgDn,\n"
        << "           O continuity C1 / G1 / C0, P constant speed / parameter t\n"
        << "  Lights:  G = night forest (game: catch the fireflies by clicking the crosshair)\n"
        << "           F flashlight on/off, L moon (directional light) on/off, B flashlight cone edge (hard/linear/smoothstep/cos^n)\n" << std::endl;
}


// =====================================================================================================================
// Lights: point, directional and spot light (multi-light shaders lights.frag / textured_lights.frag)
// =====================================================================================================================
namespace
{
    constexpr int MAX_LIGHTS = 16;                   // must match MAX_LIGHTS in the shaders
}

// Collects all enabled lights of the scene (moving lights are evaluated at the given time, the flashlight takes the
// pose of the camera) and sends them to the multi-light shaders as the uniform array "lights".
void Application::applyLights(const Scene& scene, float time)
{
    if (scene.getLights().empty()) return;

    struct GpuLight { int type; glm::vec3 position, direction, color, attenuation; float innerCos, outerCos, exponent; };
    std::vector<GpuLight> gpu;
    for (const Light& light : scene.getLights())
    {
        if (!light.enabled || static_cast<int>(gpu.size()) >= MAX_LIGHTS) continue;

        GpuLight g;
        g.type = static_cast<int>(light.type);
        g.position = light.path ? light.path(time) : light.position;
        g.direction = glm::normalize(light.direction);
        if (light.followCamera)
        {
            // flashlight held in the right hand: slightly right of and below the eye, shining in the view direction
            const glm::vec3 direction = camera.getDirection();
            const glm::vec3 right = glm::normalize(glm::cross(direction, camera.getUp()));
            const glm::vec3 up = glm::cross(right, direction);
            g.position = camera.getPosition() + 0.16f * right - 0.14f * up + 0.15f * direction;
            g.direction = direction;
        }
        // candle: the intensity flickers (sum of three sines with unrelated frequencies)
        const float flicker = 1.0f + light.flicker * (0.55f * std::sin(11.3f * time) + 0.30f * std::sin(23.7f * time + 1.3f)
            + 0.15f * std::sin(41.0f * time + 2.1f));
        g.color = light.color * flicker;
        g.attenuation = light.attenuation;
        g.innerCos = std::cos(glm::radians(light.innerAngle));
        g.outerCos = std::cos(glm::radians(light.outerAngle));
        g.exponent = light.spotExponent;
        gpu.push_back(g);
    }

    char name[64];
    for (ShaderProgram* program : multiLightPrograms)
    {
        program->use();
        program->setUniform("lightCount", static_cast<int>(gpu.size()));
        program->setUniform("spotMode", spotMode);
        program->setUniform("ambientLight", scene.getAmbient());
        program->setUniform("fogColor", scene.getClearColor());
        for (size_t i = 0; i < gpu.size(); ++i)
        {
            const int n = static_cast<int>(i);
            std::snprintf(name, sizeof(name), "lights[%d].type", n);         program->setUniform(name, gpu[i].type);
            std::snprintf(name, sizeof(name), "lights[%d].position", n);     program->setUniform(name, gpu[i].position);
            std::snprintf(name, sizeof(name), "lights[%d].direction", n);    program->setUniform(name, gpu[i].direction);
            std::snprintf(name, sizeof(name), "lights[%d].color", n);        program->setUniform(name, gpu[i].color);
            std::snprintf(name, sizeof(name), "lights[%d].attenuation", n);  program->setUniform(name, gpu[i].attenuation);
            std::snprintf(name, sizeof(name), "lights[%d].innerCos", n);     program->setUniform(name, gpu[i].innerCos);
            std::snprintf(name, sizeof(name), "lights[%d].outerCos", n);     program->setUniform(name, gpu[i].outerCos);
            std::snprintf(name, sizeof(name), "lights[%d].spotExponent", n); program->setUniform(name, gpu[i].exponent);
        }
    }
}

void Application::toggleLight(const char* tag, const char* label)
{
    Light* light = scenes[activeScene]->findLight(tag);
    if (!light)
    {
        std::cout << label << ": this scene does not have this light (try G = night forest)." << std::endl;
        return;
    }
    light->enabled = !light->enabled;
    std::cout << label << ": " << (light->enabled ? "on" : "off") << std::endl;
    updateTitle();
}

void Application::cycleSpotMode()
{
    static const char* names[] = {
        "hard edge (no falloff)", "linear falloff between the inner and outer angle",
        "smoothstep (soft natural edge)", "cos^n (like the fixed OpenGL pipeline)" };
    spotMode = (spotMode + 1) % 4;
    std::cout << "Spot light cone edge: " << names[spotMode] << std::endl;
    updateTitle();
}

// Crosshair in the centre of the window (free look scenes with a crosshair): four short strokes drawn by clearing
// small scissor rectangles - no shader or model is needed; the stencil / depth buffers stay untouched.
void Application::drawCrosshair()
{
    if (!scenes[activeScene]->hasCrosshair() || !mouseLookAlways()) return;
    const int cx = framebufferWidth / 2, cy = framebufferHeight / 2;
    glEnable(GL_SCISSOR_TEST);
    glClearColor(0.9f, 0.9f, 0.9f, 1.0f);
    const int rects[4][4] = { { cx - 12, cy - 1, 8, 2 }, { cx + 5, cy - 1, 8, 2 }, { cx - 1, cy + 5, 2, 8 }, { cx - 1, cy - 12, 2, 8 } };
    for (const auto& rect : rects)
    {
        glScissor(rect[0], rect[1], rect[2], rect[3]);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    glDisable(GL_SCISSOR_TEST);
}
