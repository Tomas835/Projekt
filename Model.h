/**
 * @file Application.h
 *
 * @brief Application - window, input, shaders, models, scenes and the render loop
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#pragma once
#include "Bezier.h"
#include "Camera.h"
#include "InstancedObject.h"
#include "CubemapTexture.h"
#include "Model.h"
#include "Scene.h"
#include "ShaderProgram.h"
#include "Skybox.h"
#include "Terrain.h"
#include "Texture.h"
#include "Transform.h"
#include <string>
#include <vector>

// What a click with the left mouse button does (keys I / V / M)
enum class InteractionMode
{
    Select,   // I: identification - the id under the cursor is read from the stencil buffer
    Place,    // V: unProject the cursor to the world and insert the chosen model there
    Path      // M: two clicks (A, B) define the line along which the chosen model starts to move
};

class Application
{
public:
    explicit Application(bool broken);
    ~Application();

    void initialization();
    void createShaders();
    void createModels();
    void createScenes();
    void run();


    void onCursorMoved(double x, double y);
    void onMouseButton(int button, int action);
    void onFramebufferResized(int width, int height);

private:
    // one method per scene (ApplicationScenes.cpp)
    void createTriangleScene();       // 1: triangle + square, order of the transformations (SPACE)
    void createBallScene();           // 2
    void createForestScene();         // 3: forest on the terrain, clocks
    void createLoginScene();          // 4: own login
    void createSolarSystemScene();    // 5: Sun, planets, Moon, rockets
    void createSpheresScene();        // 6: four spheres - constant / Lambert / Phong / Blinn
    void createClockScene();          // 7
    void createNormalsScene();        // 8: wrong / correct normal conversion
    void createFarSideScene();        // 9: highlight on the far side
    void createNightForestScene();    // 0: night forest with one firefly
    void createTexturesScene();       // T: textures + skybox
    void createGameScene();           // G: night forest game with more lights
    void createClassroomScene();      // U: classroom EB408
    void createBezierScene();         // K: train on a Bezier spline, instanced forest (ApplicationBezier.cpp)

    // Bezier scene
    void rebuildTrack();                               // instance matrices of the track after a change of the curve
    void moveControlPoint(float deltaTime);            // arrows / PgUp / PgDn move the selected control point
    void cycleContinuity();                            // O
    void toggleSpeedMode();                            // P
    std::string bezierTitle() const;

    void processInput();
    void setScene(int index);
    void updateTitle();
    void updateClock();
    void applyLight(const Scene& scene, float time);   // time is needed for the moving light (firefly)

    // --- interaction with the 3D scene: picking (stencil buffer), unProject, inserting and moving models ---
    bool keyTriggered(int key);                        // true once per key press
    bool mouseLookAlways() const;                      // free look with the hidden cursor (cursor mode is off)
    void applyCursorMode();
    void toggleCursorMode();                           // TAB
    void setMode(InteractionMode newMode);             // I / V / M
    void cycleModel();                                 // N: next model of the scene palette
    void cancelPath();                                 // C: forget the point A (and remove its marker)
    void deleteSelected();                             // X / Delete
    void handlePick();                                 // reads stencil + depth under the cursor after the scene is drawn
    void pickSelect(Scene& scene, unsigned int index, const glm::vec3& world);
    void pickPlace(Scene& scene, bool hit, const glm::vec3& world);
    void pickPath(Scene& scene, bool hit, const glm::vec3& world);
    void drawSelection(float time);                    // outline of the selected object
    void printControls() const;

    // --- more lights: point, directional, spot (flashlight of the player) ---
    void applyLights(const Scene& scene, float time);  // sends all enabled lights of the scene to the multi-light shaders
    void toggleLight(const char* tag, const char* name);   // F: flashlight, L: moon
    void cycleSpotMode();                              // B: falloff of the spot light cone
    void drawCrosshair();                              // crosshair in the centre (free look scenes with a crosshair)

    bool broken;
    GLFWwindow* window;
    ShaderProgram* basicProgram;
    ShaderProgram* redProgram;
    ShaderProgram* clockProgram;
    ShaderProgram* constantProgram;   // ambient
    ShaderProgram* lambertProgram;    // ambient + diffuse
    ShaderProgram* phongProgram;      // + specular (reflect vector)
    ShaderProgram* blinnProgram;      // + specular (half-vector)
    ShaderProgram* phongWrongNormalsProgram; // Phong + WRONG normal conversion (mat3(M) * n)
    ShaderProgram* phongLeakProgram;         // Phong without clipping the highlight on the far side (shininess = 1)
    ShaderProgram* phongClipProgram;         // Phong with the highlight clipped on the far side (shininess = 1)
    ShaderProgram* nightMatteProgram;        // night forest, matte material (ground, bushes)
    ShaderProgram* nightTreeProgram;         // night forest, slightly shinier material (trees)
    ShaderProgram* texturedProgram;          // texture only, without lighting
    ShaderProgram* texturedPhongProgram;     // Phong, material color from the texture
    ShaderProgram* skyboxProgram;            // cube map sky
    std::vector<ShaderProgram*> litPrograms; // all programs that use lighting (receive the light uniforms)
    // multi-light Phong (lights.frag / textured_lights.frag): up to 16 lights of the scene, different materials
    ShaderProgram* lightsMatteProgram = nullptr;         // vertex color, matte (ground, bushes)
    ShaderProgram* lightsTreeProgram = nullptr;          // vertex color, slightly shinier (trees, lamp post)
    ShaderProgram* texturedLightsProgram = nullptr;      // texture, matte (grass terrain)
    ShaderProgram* texturedLightsShinyProgram = nullptr; // texture, shinier (Shrek, Fiona, furniture)
    std::vector<ShaderProgram*> multiLightPrograms;
    ShaderProgram* instancedProgram = nullptr;         // instancing: model matrix of each instance from a VBO
    std::vector<InstancedObject*> instancedObjects;    // owned
    std::vector<Model*> models;
    std::vector<Texture*> textures;          // 2D textures (shared by the objects, owned by the Application)
    CubemapTexture* skyboxTexture;
    Skybox* skybox;
    std::vector<Scene*> scenes;
    int activeScene;
    int classroomScene;               // index of the EB408 scene (U key)
    int texturesScene;                // index of the texture scene (T key)

    CompositePtr triangleTransform;
    bool translateFirst;

    bool resizeCorrect;               // R key: correct / wrong viewport and projection update on window resize
    int framebufferWidth;             // last known framebuffer size
    int framebufferHeight;

    Camera camera;
    Terrain terrain;                  // heights of the terrain (forest, game)
    bool lookActive;
    float moveSpeed;
    bool firstMouse;
    double lastCursorX;
    double lastCursorY;
    double lastFrameTime;

    // interaction state
    InteractionMode mode = InteractionMode::Select;
    bool cursorMode = false;          // TAB: visible cursor in the scenes with free look (the right button then looks around)
    bool pickPending = false;         // the left button was pressed -> the pixel under the cursor is read after drawing
    double pickX = 0.0, pickY = 0.0;  // cursor position of that click (window coordinates, origin top-left)
    unsigned int selectedId = 0;      // id of the selected object (0 = nothing)
    int paletteIndex = 0;             // chosen model of the scene palette (N)
    bool hasPointA = false;           // M mode: the first point of the line is already chosen
    glm::vec3 pointA = glm::vec3(0.0f);
    unsigned int markerId = 0;        // id of the small ball marking the point A
    int pathScene = -1;               // scene that contains the marker
    int hits = 0;                     // deleted moving models

    // night forest game (G key): catch the fireflies
    int gameScene = -1;               // index of the game scene
    int spotMode = 2;                 // B: 0 hard edge, 1 linear, 2 smoothstep, 3 cos^n
    int firefliesCaught = 0;
    int firefliesTotal = 0;
    double gameStartTime = -1.0;      // time of the first visit of the game scene
    double gameFinishTime = -1.0;     // time when the last firefly was caught

    // Bezier scene (K)
    struct ControlLink { unsigned int objectId; BezierSpline* spline; int index; };   // ball <-> control point
    int bezierScene = -1;
    BezierSplinePtr track;            // closed Bezier spline (4 cubic segments) - the railway
    BezierSplinePtr cubic;            // one cubic Bezier curve (4 control points)
    std::vector<ControlLink> controlLinks;
    InstancedObject* sleepers = nullptr;
    InstancedObject* rails = nullptr;
    InstancedObject* handleLines = nullptr;
    InstancedObject* curveDots = nullptr;
    unsigned int trackVersion = ~0u;  // version of the curves the track was built for
    unsigned int cubicVersion = ~0u;
};