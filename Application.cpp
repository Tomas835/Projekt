/**
 * @file Application.cpp
 *
 * @brief Application - window, input, shaders, models, scenes and the render loop
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#include "Application.h"
#include "ModelFactory.h"
#include "ObjLoader.h"
#include "ResourceIds.h"
#include "models/earth.h"
#include "models/moon.h"
#include "models/sphere.h"
#include "models/sun.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <iostream>

using namespace ModelFactory;


namespace
{
    constexpr float MOUSE_SENSITIVITY = 0.0025f;

    void cursorPosCallback(GLFWwindow* window, double x, double y)
    {
        static_cast<Application*>(glfwGetWindowUserPointer(window))->onCursorMoved(x, y);
    }

    void mouseButtonCallback(GLFWwindow* window, int button, int action, int)
    {
        static_cast<Application*>(glfwGetWindowUserPointer(window))->onMouseButton(button, action);
    }

    void framebufferSizeCallback(GLFWwindow* window, int width, int height)
    {
        static_cast<Application*>(glfwGetWindowUserPointer(window))->onFramebufferResized(width, height);
    }
}

Application::Application(bool b)
    : broken(b), window(nullptr), basicProgram(nullptr), redProgram(nullptr), clockProgram(nullptr),
    constantProgram(nullptr), lambertProgram(nullptr), phongProgram(nullptr), blinnProgram(nullptr),
    phongWrongNormalsProgram(nullptr), phongLeakProgram(nullptr), phongClipProgram(nullptr),
    nightMatteProgram(nullptr), nightTreeProgram(nullptr),
    texturedProgram(nullptr), texturedPhongProgram(nullptr), skyboxProgram(nullptr),
    skyboxTexture(nullptr), skybox(nullptr), activeScene(0), classroomScene(-1), texturesScene(-1),
    triangleTransform(nullptr), translateFirst(true),
    resizeCorrect(true), framebufferWidth(0), framebufferHeight(0),
    lookActive(false), moveSpeed(1.5f), firstMouse(true), lastCursorX(0.0), lastCursorY(0.0), lastFrameTime(0.0) {}

Application::~Application()
{
    for (Scene* scene : scenes) delete scene;
    for (Model* model : models) delete model;
    for (Texture* texture : textures) delete texture;
    delete skybox;
    delete skyboxTexture;
    delete texturedProgram;
    delete instancedProgram;
    for (InstancedObject* object : instancedObjects) delete object;
    delete texturedPhongProgram;
    delete skyboxProgram;
    delete basicProgram;
    delete redProgram;
    delete clockProgram;
    delete constantProgram;
    delete lambertProgram;
    delete phongProgram;
    delete blinnProgram;
    delete phongWrongNormalsProgram;
    delete phongLeakProgram;
    delete phongClipProgram;
    delete nightMatteProgram;
    delete nightTreeProgram;
    for (ShaderProgram* program : multiLightPrograms) delete program;

    // the OpenGL objects above are deleted while the context still exists, then GLFW is closed
    if (window) glfwDestroyWindow(window);
    glfwTerminate();
}

void Application::initialization()
{
    if (!glfwInit()) std::exit(EXIT_FAILURE);

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    glfwWindowHint(GLFW_STENCIL_BITS, 8);   // picking: the id of the object under the cursor is stored in the stencil buffer

    window = glfwCreateWindow(1000, 700, "ZPG", nullptr, nullptr);
    if (!window)
    {
        glfwTerminate();
        std::exit(EXIT_FAILURE);
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress))
    {
        std::printf("GLAD initialization failed\n");
        std::exit(EXIT_FAILURE);
    }

    std::printf("OpenGL Version: %s\n", glGetString(GL_VERSION));
    std::printf("Renderer: %s\n", glGetString(GL_RENDERER));
    std::printf("GLSL: %s\n", glGetString(GL_SHADING_LANGUAGE_VERSION));

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_STENCIL_TEST);
    // stencil operations: (stencil test fails, depth test fails, both pass) -> the id is written (GL_REPLACE) only
    // for fragments that are really visible; an object hidden behind another one leaves the stencil buffer untouched
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);   // filtering across the edges of the skybox faces (no visible seams)

    glfwSetWindowUserPointer(window, this);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);

    int width = 0, height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    onFramebufferResized(width, height);
}

void Application::onMouseButton(int button, int action)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT)
    {
        // The click only remembers the cursor position; the stencil / depth buffer is read in run() right after
        // the scene is drawn (after glfwSwapBuffers the content of the back buffer is undefined).
        if (action == GLFW_PRESS && !mouseLookAlways())
        {
            glfwGetCursorPos(window, &pickX, &pickY);
            pickPending = true;
        }
        else if (action == GLFW_PRESS && scenes[activeScene]->hasCrosshair())
        {
            // free look with the crosshair: the click picks the pixel in the centre of the window
            int windowWidth = 0, windowHeight = 0;
            glfwGetWindowSize(window, &windowWidth, &windowHeight);
            pickX = 0.5 * windowWidth;
            pickY = 0.5 * windowHeight;
            pickPending = true;
        }
        return;
    }
    if (button != GLFW_MOUSE_BUTTON_RIGHT) return;
    if (action == GLFW_PRESS)
    {
        lookActive = true;
        firstMouse = true;
    }
    else if (action == GLFW_RELEASE)
    {
        lookActive = false;
    }
}

void Application::onCursorMoved(double x, double y)
{
    if (!lookActive && !mouseLookAlways()) return;

    if (firstMouse)
    {
        lastCursorX = x;
        lastCursorY = y;
        firstMouse = false;
        return;
    }

    const float dx = static_cast<float>(x - lastCursorX);
    const float dy = static_cast<float>(y - lastCursorY);
    lastCursorX = x;
    lastCursorY = y;

    camera.rotate(dx * MOUSE_SENSITIVITY, dy * MOUSE_SENSITIVITY);
}

void Application::onFramebufferResized(int width, int height)
{
    if (width <= 0 || height <= 0) return;   // minimized window
    framebufferWidth = width;
    framebufferHeight = height;

    glViewport(0, 0, width, height);
    if (resizeCorrect)
    {
        // CORRECT: both the viewport and the aspect ratio of the projection match the new window size
        camera.setAspect(static_cast<float>(width) / static_cast<float>(height));
    }
    // WRONG (resizeCorrect == false): the viewport changes, but the projection keeps the old aspect ratio,
    // so the scene (e.g. the ball) gets distorted when the window is resized.
}

void Application::createShaders()
{
    basicProgram = new ShaderProgram("shaders/basic.vert", "shaders/basic.frag");

    const char* redFrag = broken ? "shaders/broken.frag" : "shaders/red.frag";
    redProgram = new ShaderProgram("shaders/basic.vert", redFrag);


    clockProgram = new ShaderProgram("shaders/clock.vert", "shaders/basic.frag");

    camera.attach(basicProgram);
    camera.attach(redProgram);
    camera.attach(clockProgram);

    // Four lighting models - shared vertex shader, different fragment shaders
    constantProgram = new ShaderProgram("shaders/lit.vert", "shaders/constant.frag");
    lambertProgram = new ShaderProgram("shaders/lit.vert", "shaders/lambert.frag");
    phongProgram = new ShaderProgram("shaders/lit.vert", "shaders/phong.frag");
    blinnProgram = new ShaderProgram("shaders/lit.vert", "shaders/blinn.frag");

    camera.attach(constantProgram);
    camera.attach(lambertProgram);
    camera.attach(phongProgram);
    camera.attach(blinnProgram);

    // Wrong normal conversion (mat3(M) * n) and Phong without / with clipping of the far-side highlight.
    // The shininess exponent is set to 1 so the highlight is wide and the far-side leak is clearly visible.
    phongWrongNormalsProgram = new ShaderProgram("shaders/lit_wrong.vert", "shaders/phong.frag");
    phongLeakProgram = new ShaderProgram("shaders/lit.vert", "shaders/phong_leak.frag");
    phongClipProgram = new ShaderProgram("shaders/lit.vert", "shaders/phong.frag");
    phongLeakProgram->use();
    phongLeakProgram->setUniform("shininess", 1.0f);
    phongClipProgram->use();
    phongClipProgram->setUniform("shininess", 1.0f);

    // Night forest: Phong with attenuation, two materials (matte and slightly shinier)
    nightMatteProgram = new ShaderProgram("shaders/lit.vert", "shaders/night.frag");
    nightTreeProgram = new ShaderProgram("shaders/lit.vert", "shaders/night.frag");
    nightMatteProgram->use();
    nightMatteProgram->setUniform("specularStrength", 0.02f);
    nightMatteProgram->setUniform("shininess", 4.0f);
    nightTreeProgram->use();
    nightTreeProgram->setUniform("specularStrength", 0.10f);
    nightTreeProgram->setUniform("shininess", 16.0f);

    camera.attach(phongWrongNormalsProgram);
    camera.attach(phongLeakProgram);
    camera.attach(phongClipProgram);
    camera.attach(nightMatteProgram);
    camera.attach(nightTreeProgram);

    // Textures: texture only / Phong with the texture as the material color; skybox (cube map)
    texturedProgram = new ShaderProgram("shaders/textured.vert", "shaders/textured.frag");
    instancedProgram = new ShaderProgram("shaders/instanced.vert", "shaders/basic.frag");   // instancing (trees, grass, track)
    camera.attach(instancedProgram);
    texturedPhongProgram = new ShaderProgram("shaders/textured.vert", "shaders/textured_phong.frag");
    skyboxProgram = new ShaderProgram("shaders/skybox.vert", "shaders/skybox.frag");
    camera.attach(texturedProgram);
    camera.attach(texturedPhongProgram);
    camera.attach(skyboxProgram);

    // Multi-light Phong: any number (max 16) of point / directional / spot lights, see lights.frag
    lightsMatteProgram = new ShaderProgram("shaders/lit.vert", "shaders/lights.frag");
    lightsTreeProgram = new ShaderProgram("shaders/lit.vert", "shaders/lights.frag");
    texturedLightsProgram = new ShaderProgram("shaders/textured.vert", "shaders/textured_lights.frag");
    texturedLightsShinyProgram = new ShaderProgram("shaders/textured.vert", "shaders/textured_lights.frag");
    lightsMatteProgram->use();
    lightsMatteProgram->setUniform("specularStrength", 0.02f);
    lightsMatteProgram->setUniform("shininess", 4.0f);
    lightsTreeProgram->use();
    lightsTreeProgram->setUniform("specularStrength", 0.10f);
    lightsTreeProgram->setUniform("shininess", 16.0f);
    texturedLightsProgram->use();
    texturedLightsProgram->setUniform("specularStrength", 0.03f);
    texturedLightsProgram->setUniform("shininess", 6.0f);
    texturedLightsProgram->setUniform("materialTint", glm::vec3(0.55f, 0.62f, 0.5f));   // the grass texture is very bright
    texturedLightsShinyProgram->use();
    texturedLightsShinyProgram->setUniform("specularStrength", 0.25f);
    texturedLightsShinyProgram->setUniform("shininess", 32.0f);
    multiLightPrograms = { lightsMatteProgram, lightsTreeProgram, texturedLightsProgram, texturedLightsShinyProgram };
    for (ShaderProgram* program : multiLightPrograms) camera.attach(program);

    litPrograms = { constantProgram, lambertProgram, phongProgram, blinnProgram,
        phongWrongNormalsProgram, phongLeakProgram, phongClipProgram, nightMatteProgram, nightTreeProgram,
        texturedPhongProgram };
}

void Application::createModels()
{
    models.push_back(createTriangleModel()); // TRIANGLE
    models.push_back(new Model(sphere, sizeof(sphere) / sizeof(float))); // SPHERE
    models.push_back(createSignatureModel()); // SIGNATURE
    models.push_back(new Model(sun, sizeof(sun) / sizeof(float), 9, 3, 6)); // SUN (position, color, normal)
    models.push_back(new Model(earth, sizeof(earth) / sizeof(float), 9, 3, 6)); // EARTH
    models.push_back(new Model(moon, sizeof(moon) / sizeof(float), 9, 3, 6)); // MOON
    models.push_back(createClockModel()); // CLOCK (position, normal, color + dial)

    models.push_back(makeModel(proc::ground(8, 7))); // GROUND
    models.push_back(makeModel(proc::post())); // POST
    models.push_back(makeModel(proc::conifer(glm::vec3(0.08f, 0.36f, 0.13f)))); // dark conifer
    models.push_back(makeModel(proc::conifer(glm::vec3(0.16f, 0.50f, 0.17f)))); // lighter conifer
    models.push_back(makeModel(proc::broadleaf(glm::vec3(0.20f, 0.52f, 0.14f)))); // broadleaf tree
    models.push_back(makeModel(proc::broadleaf(glm::vec3(0.34f, 0.62f, 0.20f)))); // light broadleaf tree
    models.push_back(makeModel(proc::bush(glm::vec3(0.12f, 0.42f, 0.14f)))); // dark bush
    models.push_back(makeModel(proc::bush(glm::vec3(0.26f, 0.55f, 0.18f)))); // light bush

    {
        const proc::Data rocket = proc::rocket();
        models.push_back(new Model(rocket.data(), static_cast<int>(rocket.size()), 9, 3, 6)); // ROCKET
    }
    models.push_back(createLitSphere(glm::vec3(0.25f, 0.55f, 0.95f)));  // LIT_SPHERE (test sphere)
    models.push_back(createLitSphere(glm::vec3(0.62f, 0.58f, 0.55f)));  // MERCURY
    models.push_back(createLitSphere(glm::vec3(0.90f, 0.75f, 0.45f)));  // VENUS
    models.push_back(createLitSphere(glm::vec3(0.80f, 0.30f, 0.15f)));  // MARS
    models.push_back(createLitSphere(glm::vec3(0.80f, 0.62f, 0.42f)));  // JUPITER
    models.push_back(createLitSphere(glm::vec3(1.00f, 0.95f, 0.60f)));  // LIGHT_MARKER

    // Lit versions (with normals, pure material colors) of the forest models for the night scene.
    // The order must match the ModelId enum.
    models.push_back(makeLitModel([] { return proc::ground(8, 7); }));                                // NIGHT_GROUND
    models.push_back(makeLitModel([] { return proc::conifer(glm::vec3(0.08f, 0.36f, 0.13f)); }));     // NIGHT_CONIFER_DARK
    models.push_back(makeLitModel([] { return proc::conifer(glm::vec3(0.16f, 0.50f, 0.17f)); }));     // NIGHT_CONIFER_LIGHT
    models.push_back(makeLitModel([] { return proc::broadleaf(glm::vec3(0.20f, 0.52f, 0.14f)); }));   // NIGHT_ROUND_MID
    models.push_back(makeLitModel([] { return proc::broadleaf(glm::vec3(0.34f, 0.62f, 0.20f)); }));   // NIGHT_ROUND_LIGHT
    models.push_back(makeLitModel([] { return proc::bush(glm::vec3(0.12f, 0.42f, 0.14f)); }));        // NIGHT_BUSH_DARK
    models.push_back(makeLitModel([] { return proc::bush(glm::vec3(0.26f, 0.55f, 0.18f)); }));        // NIGHT_BUSH_LIGHT
    models.push_back(createLitSphere(glm::vec3(1.00f, 1.00f, 0.55f)));                                // FIREFLY (glowing ball)

    // ---------------------------------------------------------------
    // Textured models from OBJ files (position + normal + uv). The order must match the ModelId enum.
    // The classroom models were exported from the .blend files on LMS (Blender Z-up -> OpenGL Y-up, meters).
    // ---------------------------------------------------------------
    models.push_back(ObjLoader::loadModel("models/shrek/shrek.obj"));          // SHREK
    models.push_back(ObjLoader::loadModel("models/shrek/fiona.obj"));          // FIONA
    models.push_back(ObjLoader::loadModel("models/shrek/toiled.obj"));         // TOILET (outhouse)
    models.push_back(createTexturedPlane(8.0f));                               // WOOD_PLANE (texture repeated 8x)
    models.push_back(ObjLoader::loadModel("models/skybox/skybox.obj"));        // SKYBOX_CUBE
    models.push_back(ObjLoader::loadModel("models/eb408/eb408.obj"));          // EB408_ROOM
    models.push_back(ObjLoader::loadModel("models/eb408/door.obj"));           // DOOR (door + frame)
    models.push_back(ObjLoader::loadModel("models/eb408/whiteboard.obj"));     // WHITEBOARD
    models.push_back(ObjLoader::loadModel("models/eb408/chair.obj"));          // CHAIR
    models.push_back(ObjLoader::loadModel("models/eb408/table.obj"));          // TABLE
    models.push_back(ObjLoader::loadModel("models/teren/teren.obj"));          // TERRAIN (hills, 200 x 200 m)

    // night forest game: glowing balls (drawn with the constant shader = emissive) and the lamp post
    models.push_back(createLitSphere(glm::vec3(0.60f, 1.00f, 0.40f)));         // FIREFLY_GREEN
    models.push_back(createLitSphere(glm::vec3(0.50f, 0.80f, 1.00f)));         // FIREFLY_BLUE
    models.push_back(createLitSphere(glm::vec3(0.88f, 0.92f, 1.00f)));         // MOON_BALL
    models.push_back(createLitSphere(glm::vec3(1.00f, 0.90f, 0.65f)));         // LAMP_BULB
    models.push_back(makeLitModel([] {                                         // LAMP_POST (pole + shade, with normals)
        proc::Data d;
        proc::addLitFrustum(d, 0.0f, 0.07f, 2.45f, 0.04f, 12, glm::vec3(0.16f, 0.17f, 0.19f));
        proc::addLitFrustum(d, 2.38f, 0.30f, 2.62f, 0.07f, 16, glm::vec3(0.12f, 0.13f, 0.15f));
        return d;
        }));

    models.push_back(createSquareModel());                                     // SQUARE

    // Bezier scene (the order must match the ModelId enum)
    models.push_back(makeModel(proc::conifer(glm::vec3(0.08f, 0.36f, 0.13f))));    // INST_CONIFER_DARK
    models.push_back(makeModel(proc::conifer(glm::vec3(0.16f, 0.50f, 0.17f))));    // INST_CONIFER_LIGHT
    models.push_back(makeModel(proc::broadleaf(glm::vec3(0.20f, 0.52f, 0.14f))));  // INST_ROUND_MID
    models.push_back(makeModel(proc::broadleaf(glm::vec3(0.34f, 0.62f, 0.20f))));  // INST_ROUND_LIGHT
    models.push_back(createGrassModel());                                          // INST_GRASS
    models.push_back(createBoxModel(glm::vec3(0.45f, 0.30f, 0.18f)));              // INST_SLEEPER (wood)
    models.push_back(createBoxModel(glm::vec3(0.55f, 0.57f, 0.60f)));              // INST_RAIL (steel)
    models.push_back(createBoxModel(glm::vec3(0.95f, 0.95f, 0.95f)));              // INST_HANDLE_LINE
    models.push_back(createLitSphere(glm::vec3(1.0f, 0.45f, 0.10f)));              // INST_CURVE_DOT
    models.push_back(createLocomotiveModel());                                     // LOCOMOTIVE
    models.push_back(createWagonModel(glm::vec3(0.20f, 0.40f, 0.80f)));            // WAGON_BLUE
    models.push_back(createWagonModel(glm::vec3(0.25f, 0.60f, 0.25f)));            // WAGON_GREEN
    models.push_back(createTexturedPlane(60.0f));                                  // GRASS_PLANE

    // Every model has its own texture; the order must match the TextureId enum.
    textures.push_back(new Texture("models/shrek/shrek.png"));                 // TEX_SHREK
    textures.push_back(new Texture("models/shrek/fiona.png"));                 // TEX_FIONA
    textures.push_back(new Texture("models/shrek/toiled.jpg"));                // TEX_TOILET
    textures.push_back(new Texture("models/textures/wooden_fence.jpg"));       // TEX_WOOD (repeat)
    textures.push_back(new Texture("models/eb408/T_EB408.png"));               // TEX_EB408
    textures.push_back(new Texture("models/eb408/T_door_basecolor.png"));      // TEX_DOOR
    textures.push_back(new Texture("models/eb408/T_Whiteboard_ZPG.png"));      // TEX_WHITEBOARD (board with a ZPG topic)
    textures.push_back(new Texture("models/eb408/T_OrangeChair_BaseColor.png")); // TEX_CHAIR
    textures.push_back(new Texture("models/eb408/T_Table_BaseColor.png"));     // TEX_TABLE
    textures.push_back(new Texture("models/teren/grass.png"));                 // TEX_GRASS (repeat, uv outside 0..1)

    // Skybox = cube map (6 images) + unit cube + its own shader
    skyboxTexture = new CubemapTexture("models/skybox/cubemap", ".jpg");
    skybox = new Skybox(models[SKYBOX_CUBE], skyboxProgram, skyboxTexture);
}

void Application::updateTitle()
{
    std::string title = "ZPG - " + scenes[activeScene]->getName();
    if (activeScene == 0)
        title += translateFirst ? " | order: translate, rotate (T*R)"
        : " | order: rotate, translate (R*T)";
    // show the current resize mode (toggled with the R key)
    title += resizeCorrect ? " | resize: correct (R)" : " | resize: WRONG (R)";
    title += " | T textures, U classroom, K Bezier";
    title += bezierTitle();

    // interaction: mode (I / V / M), the model to insert (N), selected object
    const char* modeText = mode == InteractionMode::Select ? "select" : mode == InteractionMode::Place ? "place" : "moving model";
    title += std::string(" | mode [I/V/M]: ") + modeText;
    const std::vector<Spawnable>& palette = scenes[activeScene]->getPalette();
    if (!palette.empty() && mode != InteractionMode::Select)
        title += " | model [N]: " + palette[paletteIndex % palette.size()].name;
    if (selectedId != 0)
    {
        const DrawableObject* selected = scenes[activeScene]->find(selectedId);
        if (selected) title += " | selected ID " + std::to_string(selectedId) + " (" + selected->getLabel() + ")";
    }
    if (hits > 0) title += " | hits: " + std::to_string(hits);
    if (activeScene == gameScene)
    {
        static const char* spotNames[] = { "hard", "linear", "smoothstep", "cos^n" };
        const Light* flashlight = scenes[activeScene]->findLight("flashlight");
        const Light* moonLight = scenes[activeScene]->findLight("moon");
        title += " | fireflies " + std::to_string(firefliesCaught) + "/" + std::to_string(firefliesTotal);
        if (gameFinishTime >= 0.0) title += " WIN in " + std::to_string(static_cast<int>(gameFinishTime - gameStartTime)) + " s";
        title += std::string(" | flashlight [F]: ") + (flashlight && flashlight->enabled ? "on" : "off");
        title += std::string(" | moon [L]: ") + (moonLight && moonLight->enabled ? "on" : "off");
        title += std::string(" | cone edge [B]: ") + spotNames[spotMode];
    }
    glfwSetWindowTitle(window, title.c_str());
}

void Application::updateClock()
{
    using namespace std::chrono;
    const auto now = system_clock::now();
    const std::time_t t = system_clock::to_time_t(now);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    const double fraction = static_cast<double>(duration_cast<milliseconds>(now.time_since_epoch()).count() % 1000) / 1000.0;
    const float seconds = static_cast<float>(local.tm_hour * 3600 + local.tm_min * 60 + local.tm_sec + fraction);

    clockProgram->use();
    clockProgram->setUniform("clockSeconds", seconds);
}

// Sends the scene light (position, color, attenuation) to every program that uses lighting.
// Called every frame because the light can move (firefly).
void Application::applyLight(const Scene& scene, float time)
{
    for (ShaderProgram* program : litPrograms)
    {
        program->use();
        // not every lit shader has every uniform (e.g. attenuation exists only in night.frag)
        if (program->hasUniform("lightPosition")) program->setUniform("lightPosition", scene.getLightPosition(time));
        if (program->hasUniform("lightColor")) program->setUniform("lightColor", scene.getLightColor());
        if (program->hasUniform("lightAttenuation")) program->setUniform("lightAttenuation", scene.getLightAttenuation());
    }
}

void Application::setScene(int index)
{
    if (index >= 0 && index < static_cast<int>(scenes.size()))
    {
        cancelPath();                     // the marker of the point A belongs to the old scene
        selectedId = 0;
        paletteIndex = 0;
        mode = InteractionMode::Select;
        cursorMode = false;
        pickPending = false;
        activeScene = index;
        const Scene* scene = scenes[activeScene];
        camera.setPose(scene->getCameraEye(), scene->getCameraFi(), scene->getCameraAlpha());
        moveSpeed = scene->getMoveSpeed();
        applyLight(*scene, static_cast<float>(glfwGetTime()));
        if (activeScene == gameScene && gameStartTime < 0.0) gameStartTime = glfwGetTime();
        applyCursorMode();                // hidden cursor (free look) / visible cursor
        std::cout << "Active scene: " << activeScene + 1 << " - "
            << scenes[activeScene]->getName() << std::endl;
        updateTitle();
    }
}

void Application::processInput()
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);

    // scenes 1-9 are on the keys 1-9, scene 10 is on the key 0
    for (int i = 0; i < static_cast<int>(scenes.size()) && i < 10; ++i)
    {
        const int key = (i < 9) ? GLFW_KEY_1 + i : GLFW_KEY_0;
        if (keyTriggered(key)) setScene(i);
    }
    if (keyTriggered(GLFW_KEY_T)) setScene(texturesScene);     // textures + skybox
    if (keyTriggered(GLFW_KEY_U)) setScene(classroomScene);    // classroom EB408
    if (keyTriggered(GLFW_KEY_G)) setScene(gameScene);         // night forest game
    if (keyTriggered(GLFW_KEY_K)) setScene(bezierScene);       // Bezier spline + instancing
    if (keyTriggered(GLFW_KEY_O)) cycleContinuity();           // C1 / G1 / C0
    if (keyTriggered(GLFW_KEY_P)) toggleSpeedMode();           // constant speed / parameter t

    // lights: F = flashlight, L = moon, B = edge of the spot light cone
    if (keyTriggered(GLFW_KEY_F)) toggleLight("flashlight", "Flashlight");
    if (keyTriggered(GLFW_KEY_L)) toggleLight("moon", "Moon (directional light)");
    if (keyTriggered(GLFW_KEY_B)) cycleSpotMode();

    // interaction: TAB cursor, I / V / M mode, N next model, X / Delete delete, C cancel the point A
    if (keyTriggered(GLFW_KEY_TAB)) toggleCursorMode();
    if (keyTriggered(GLFW_KEY_I)) setMode(InteractionMode::Select);
    if (keyTriggered(GLFW_KEY_V)) setMode(InteractionMode::Place);
    if (keyTriggered(GLFW_KEY_M)) setMode(InteractionMode::Path);
    if (keyTriggered(GLFW_KEY_N)) cycleModel();
    if (keyTriggered(GLFW_KEY_X)) deleteSelected();
    if (keyTriggered(GLFW_KEY_DELETE)) deleteSelected();
    if (keyTriggered(GLFW_KEY_C)) cancelPath();

    // R: correct / wrong update of the viewport and the projection on window resize
    if (keyTriggered(GLFW_KEY_R))
    {
        resizeCorrect = !resizeCorrect;
        std::cout << (resizeCorrect ? "Window resize: CORRECT (viewport + projection)"
            : "Window resize: WRONG (only the viewport, the projection is not updated)") << std::endl;
        if (resizeCorrect) onFramebufferResized(framebufferWidth, framebufferHeight);
        updateTitle();
    }

    // SPACE: swap the order of the translation and the rotation of the triangle (scene 1)
    if (keyTriggered(GLFW_KEY_SPACE) && triangleTransform)
    {
        triangleTransform->swap(0, 1);
        translateFirst = !translateFirst;
        std::cout << (translateFirst ? "Order: translate, rotate (T*R)" : "Order: rotate, translate (R*T)") << std::endl;
        updateTitle();
    }

    // camera movement: W / S / A / D, Q / E down / up
    const double now = glfwGetTime();
    const float deltaTime = static_cast<float>(now - lastFrameTime);
    const float step = moveSpeed * deltaTime;
    lastFrameTime = now;
    moveControlPoint(deltaTime);                               // Bezier scene: arrows move the selected control point

    float forward = 0.0f, right = 0.0f, upward = 0.0f;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) forward += step;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) forward -= step;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) right += step;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) right -= step;
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) upward += step;
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) upward -= step;
    if (forward != 0.0f || right != 0.0f) camera.move(forward, right);
    if (upward != 0.0f) camera.moveUp(upward);
}

void Application::run()
{
    if (!scenes.empty()) setScene(activeScene);
    lastFrameTime = glfwGetTime();
    printControls();

    while (!glfwWindowShouldClose(window))
    {
        processInput();

        // every scene can have its own background color (the night forest is almost black)
        const glm::vec3 clearColor = scenes.empty() ? glm::vec3(0.035f, 0.045f, 0.08f) : scenes[activeScene]->getClearColor();
        glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
        glStencilMask(0xFF);   // the stencil buffer can be cleared only when all its bits are writable
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);   // stencil 0 = "no object"

        updateClock();
        rebuildTrack();                        // Bezier scene: the track follows the moved control points
        if (!scenes.empty())
        {
            const float time = static_cast<float>(glfwGetTime());
            applyLight(*scenes[activeScene], time);    // the light can move (firefly), so update it every frame
            applyLights(*scenes[activeScene], time);   // multi-light shaders: all enabled lights of the scene
            scenes[activeScene]->draw(time);   // every object writes its id into the stencil buffer
            handlePick();                      // click: read the stencil (id) and depth under the cursor
            drawSelection(time);               // outline of the selected object
            drawCrosshair();
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

}
