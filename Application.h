#pragma once
#include "Camera.h"
#include "CubemapTexture.h"
#include "Model.h"
#include "Scene.h"
#include "ShaderProgram.h"
#include "Skybox.h"
#include "Texture.h"
#include "Transform.h"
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
    void processInput();
    void setScene(int index);
    void updateTitle();
    void updateClock();
    void applyLight(const Scene& scene, float time);   // time is needed for the moving light (firefly)
    void updateTour(float deltaTime);                  // automatic camera flight through the classroom (video)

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
    std::vector<Model*> models;
    std::vector<Texture*> textures;          // 2D textures (shared by the objects, owned by the Application)
    CubemapTexture* skyboxTexture;
    Skybox* skybox;
    std::vector<Scene*> scenes;
    int activeScene;
    int classroomScene;               // index of the EB408 scene (U key; automatic tour is available only there)
    int texturesScene;                // index of the texture scene (T key)

    bool tourActive;                  // P key: automatic camera flight through the classroom
    float tourTime;

    CompositePtr triangleTransform;
    bool translateFirst;

    bool resizeCorrect;               // R key: correct / wrong viewport and projection update on window resize
    int framebufferWidth;             // last known framebuffer size
    int framebufferHeight;

    Camera camera;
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
};