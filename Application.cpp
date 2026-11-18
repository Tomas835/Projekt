#include "Application.h"
#include "ObjLoader.h"
#include "models/clock.h"
#include "models/earth.h"
#include "models/moon.h"
#include "models/sphere.h"
#include "models/sun.h"
#include "models/vyl0034_logo.h"
#include "ProceduralModels.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <sstream>
#include <iostream>
#include <random>
#include <glm/gtc/matrix_transform.hpp>   // glm::unProject
#include <vector>

namespace
{
    constexpr float PI = 3.14159265358979323846f;

    Model* makeModel(std::vector<float> data)
    {
        Model* model = new Model(data.data(), static_cast<int>(data.size()));
        return model;
    }

    // Procedural model generated with normals (position, color, normal) and pure material colors
    template <class Builder>
    Model* makeLitModel(Builder build)
    {
        proc::litMode() = true;                  // addTri() emits 9 floats per vertex while this is on
        const proc::Data data = build();
        proc::litMode() = false;
        return new Model(data.data(), static_cast<int>(data.size()), 9, 3, 6);
    }

    void addTriangle(std::vector<float>& data,
        float x1, float y1, float z1,
        float x2, float y2, float z2,
        float x3, float y3, float z3,
        float r, float g, float b)
    {
        const float v[] = {
            x1,y1,z1,r,g,b, x2,y2,z2,r,g,b, x3,y3,z3,r,g,b
        };
        data.insert(data.end(), std::begin(v), std::end(v));
    }

    Model* createTriangleModel()
    {
        std::vector<float> d;
        addTriangle(d, 0.0f, 0.55f, 0.0f, -0.5f, -0.45f, 0.0f, 0.5f, -0.45f, 0.0f,
            0.95f, 0.25f, 0.10f);
        return makeModel(d);
    }

    TransformPtr place(float x, float y, float z, float scale, float tilt = 0.0f)
    {
        return makeComposite({
            std::make_shared<Translate>(glm::vec3(x, y, z)),
            std::make_shared<Rotate>(tilt, glm::vec3(0, 0, 1)),
            std::make_shared<Scale>(scale)
            });
    }

    TransformPtr placeY(float x, float y, float z, float scale, float yaw)
    {
        return makeComposite({
            std::make_shared<Translate>(glm::vec3(x, y, z)),
            std::make_shared<Rotate>(yaw, glm::vec3(0, 1, 0)),
            std::make_shared<Scale>(scale)
            });
    }


    Model* createClockModel()
    {
        std::vector<float> data(clockModel, clockModel + sizeof(clockModel) / sizeof(float));
        for (size_t i = 0; i + 8 < data.size(); i += 9)
        {
            data[i] = -data[i];
            data[i + 3] = -data[i + 3];
        }

        const int seg = 48;
        const float radius = 0.93f, z = -0.012f;
        const float color[3] = { 0.95f, 0.92f, 0.80f };
        auto addVertex = [&](float x, float y) {
            data.insert(data.end(), { x, y, z, 0.0f, 0.0f, -1.0f, color[0], color[1], color[2] });
            };
        for (int i = 0; i < seg; ++i)
        {
            const float a0 = 2.0f * PI * i / seg, a1 = 2.0f * PI * (i + 1) / seg;
            addVertex(0.0f, 0.0f);
            addVertex(radius * std::cos(a0), radius * std::sin(a0));
            addVertex(radius * std::cos(a1), radius * std::sin(a1));
        }
        return new Model(data.data(), static_cast<int>(data.size()), 9, 6);
    }

    // sphere.h stores position + normal (6 floats); lighting needs position + color + normal (9 floats)
    Model* createLitSphere(const glm::vec3& color)
    {
        const int count = static_cast<int>(sizeof(sphere) / sizeof(float));
        std::vector<float> data;
        data.reserve(count / 6 * 9);
        for (int i = 0; i + 5 < count; i += 6)
        {
            data.insert(data.end(), { sphere[i], sphere[i + 1], sphere[i + 2],
                color.r, color.g, color.b,
                sphere[i + 3], sphere[i + 4], sphere[i + 5] });
        }
        return new Model(data.data(), static_cast<int>(data.size()), 9, 3, 6);
    }

    Model* createSignatureModel()
    {
        return new Model(vyl0034_logo, static_cast<int>(sizeof(vyl0034_logo) / sizeof(float)));
    }

    // Horizontal square [-1, 1] x [-1, 1] in the plane y = 0 with the normal +Y and uv coordinates 0..tiles.
    // uv > 1 together with GL_REPEAT repeats the texture (e.g. wooden boards on the ground).
    Model* createTexturedPlane(float tiles)
    {
        const float t = tiles;
        const float data[] = {
            // position          normal            uv
            -1.0f, 0.0f,  1.0f,  0.0f, 1.0f, 0.0f,  0.0f, 0.0f,
             1.0f, 0.0f,  1.0f,  0.0f, 1.0f, 0.0f,  t,    0.0f,
             1.0f, 0.0f, -1.0f,  0.0f, 1.0f, 0.0f,  t,    t,
            -1.0f, 0.0f,  1.0f,  0.0f, 1.0f, 0.0f,  0.0f, 0.0f,
             1.0f, 0.0f, -1.0f,  0.0f, 1.0f, 0.0f,  t,    t,
            -1.0f, 0.0f, -1.0f,  0.0f, 1.0f, 0.0f,  0.0f, t,
        };
        return new Model(data, static_cast<int>(sizeof(data) / sizeof(float)), 8, -1, 3, 6);
    }
}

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
    skyboxTexture(nullptr), skybox(nullptr), activeScene(0), classroomScene(-1), texturesScene(-1), tourActive(false), tourTime(0.0f),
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

    window = glfwCreateWindow(1000, 700, "ZPG - Transformace a sceny", nullptr, nullptr);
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
    texturedPhongProgram = new ShaderProgram("shaders/textured.vert", "shaders/textured_phong.frag");
    skyboxProgram = new ShaderProgram("shaders/skybox.vert", "shaders/skybox.frag");
    camera.attach(texturedProgram);
    camera.attach(texturedPhongProgram);
    camera.attach(skyboxProgram);

    litPrograms = { constantProgram, lambertProgram, phongProgram, blinnProgram,
        phongWrongNormalsProgram, phongLeakProgram, phongClipProgram, nightMatteProgram, nightTreeProgram,
        texturedPhongProgram };
}

namespace
{
    enum ModelId
    {
        TRIANGLE, SPHERE, SIGNATURE, SUN_BALL, EARTH, MOON, CLOCK,
        GROUND, POST,
        TREE_CONIFER_DARK, TREE_CONIFER_LIGHT, TREE_ROUND_MID, TREE_ROUND_LIGHT,
        BUSH_DARK, BUSH_LIGHT,
        ROCKET, LIT_SPHERE, MERCURY, VENUS, MARS, JUPITER, LIGHT_MARKER,
        NIGHT_GROUND, NIGHT_CONIFER_DARK, NIGHT_CONIFER_LIGHT, NIGHT_ROUND_MID, NIGHT_ROUND_LIGHT,
        NIGHT_BUSH_DARK, NIGHT_BUSH_LIGHT, FIREFLY,
        // textured models loaded from OBJ files
        SHREK, FIONA, TOILET, WOOD_PLANE, SKYBOX_CUBE,
        EB408_ROOM, DOOR, WHITEBOARD, CHAIR, TABLE,
        TERRAIN
    };

    enum TextureId
    {
        TEX_SHREK, TEX_FIONA, TEX_TOILET, TEX_WOOD,
        TEX_EB408, TEX_DOOR, TEX_WHITEBOARD, TEX_CHAIR, TEX_TABLE,
        TEX_GRASS
    };

    // Height of the terrain (models/teren/teren.obj) at the point (x, z). The OBJ is a regular grid of vertices, so
    // the height is a bilinear interpolation of the 4 surrounding grid points. It is used to put the trees, bushes,
    // clocks and the camera of the forest on the ground; the clicks (unProject) do not need it - they use the depth buffer.
    class TerrainHeight
    {
    public:
        explicit TerrainHeight(const std::string& objPath)
        {
            std::ifstream file(objPath);
            std::string line;
            std::vector<glm::vec3> vertices;
            while (std::getline(file, line))
            {
                if (line.size() < 2 || line[0] != 'v' || line[1] != ' ') continue;
                std::istringstream in(line.substr(2));
                glm::vec3 v(0.0f);
                in >> v.x >> v.y >> v.z;
                vertices.push_back(v);
            }
            if (vertices.empty()) return;
            minX = minZ = 1e9f;
            float maxX = -1e9f, maxZ = -1e9f;
            for (const glm::vec3& v : vertices)
            {
                minX = std::min(minX, v.x); maxX = std::max(maxX, v.x);
                minZ = std::min(minZ, v.z); maxZ = std::max(maxZ, v.z);
            }
            n = static_cast<int>(std::lround(std::sqrt(static_cast<double>(vertices.size()))));   // n x n grid
            if (n < 2 || n * n != static_cast<int>(vertices.size())) { n = 0; return; }
            step = (maxX - minX) / static_cast<float>(n - 1);
            heights.assign(static_cast<size_t>(n) * n, 0.0f);
            for (const glm::vec3& v : vertices)
            {
                const int i = std::clamp(static_cast<int>(std::lround((v.x - minX) / step)), 0, n - 1);
                const int j = std::clamp(static_cast<int>(std::lround((v.z - minZ) / step)), 0, n - 1);
                heights[static_cast<size_t>(j) * n + i] = v.y;
            }
        }

        float at(float x, float z) const
        {
            if (n == 0) return 0.0f;
            const float fx = std::clamp((x - minX) / step, 0.0f, static_cast<float>(n - 1));
            const float fz = std::clamp((z - minZ) / step, 0.0f, static_cast<float>(n - 1));
            const int i = std::min(static_cast<int>(fx), n - 2);
            const int j = std::min(static_cast<int>(fz), n - 2);
            const float tx = fx - static_cast<float>(i);
            const float tz = fz - static_cast<float>(j);
            const float h00 = heights[static_cast<size_t>(j) * n + i];
            const float h10 = heights[static_cast<size_t>(j) * n + i + 1];
            const float h01 = heights[static_cast<size_t>(j + 1) * n + i];
            const float h11 = heights[static_cast<size_t>(j + 1) * n + i + 1];
            return (h00 * (1.0f - tx) + h10 * tx) * (1.0f - tz) + (h01 * (1.0f - tx) + h11 * tx) * tz;
        }

    private:
        int n = 0;
        float minX = 0.0f, minZ = 0.0f, step = 1.0f;
        std::vector<float> heights;
    };

    // Key points of the automatic tour through the classroom: camera position and the point it looks at.
    struct TourKey { glm::vec3 eye; glm::vec3 target; };
    const TourKey CLASSROOM_TOUR[] = {
        { glm::vec3( 3.2f, 1.75f, 7.0f), glm::vec3(-3.9f, 1.5f, 3.8f) },   // overview from the back corner
        { glm::vec3( 1.2f, 1.60f, 6.2f), glm::vec3(-3.9f, 1.6f, 3.8f) },   // walking to the board
        { glm::vec3(-1.6f, 1.65f, 4.6f), glm::vec3(-3.9f, 1.6f, 3.8f) },   // the whiteboard in detail
        { glm::vec3(-2.6f, 1.55f, 1.6f), glm::vec3( 2.0f, 1.0f, 4.5f) },   // the classroom from the teacher's desk
        { glm::vec3(-0.5f, 2.10f, 1.4f), glm::vec3(-2.95f, 1.2f, 7.6f) },  // the door
        { glm::vec3( 1.5f, 1.70f, 3.2f), glm::vec3( 4.6f, 1.9f, 4.2f) },   // windows with the sky (skybox)
        { glm::vec3( 2.6f, 1.40f, 5.6f), glm::vec3(-1.0f, 0.8f, 3.0f) },   // over the student desks
    };
    constexpr int TOUR_KEY_COUNT = static_cast<int>(sizeof(CLASSROOM_TOUR) / sizeof(CLASSROOM_TOUR[0]));
    constexpr float TOUR_SEGMENT_SECONDS = 5.0f;

    // Catmull-Rom spline through the points p1, p2 (p0 and p3 are the neighbours), t in [0, 1]
    glm::vec3 catmullRom(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, float t)
    {
        const float t2 = t * t, t3 = t2 * t;
        return 0.5f * ((2.0f * p1) + (-p0 + p2) * t + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2
            + (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
    }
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

void Application::createScenes()
{
    const glm::vec3 axisY(0, 1, 0);
    const glm::vec3 axisZ(0, 0, 1);

    Scene* triangle = new Scene("Trojuhelnik");
    triangleTransform = makeComposite({
        std::make_shared<Translate>(glm::vec3(0.5f, 0.0f, 0.0f)),
        std::make_shared<DynamicRotate>(axisZ, 1.2f),
        std::make_shared<Scale>(0.45f)
        });
    translateFirst = true;
    triangle->add(models[TRIANGLE], basicProgram, triangleTransform);
    triangle->add(models[SPHERE], redProgram, place(0, 0, -0.5f, 0.03f));
    triangle->add(models[SIGNATURE], basicProgram, place(0.68f, -0.78f, -0.9f, 0.18f));
    scenes.push_back(triangle);


    Scene* ball = new Scene("Kulicka");
    ball->add(models[SPHERE], redProgram, place(0, 0, 0, 0.75f));
    ball->add(models[SIGNATURE], basicProgram, place(0.68f, -0.78f, -0.9f, 0.18f));
    scenes.push_back(ball);


    Scene* forest = new Scene("Les");
    const TerrainHeight terrain("models/teren/teren.obj");        // heights for placing the objects on the hills
    forest->setCameraStart(glm::vec3(0.0f, terrain.at(0.0f, 14.0f) + 1.7f, 14.0f), -PI / 2.0f, PI / 2.0f, 4.0f);
    forest->setFreeLook(true);
    std::mt19937 rng(34);
    auto random = [&rng](float lo, float hi) {
        return std::uniform_real_distribution<float>(lo, hi)(rng);
        };

    // the ground is the terrain model with the grass texture (unlit textured shader - the forest has no light)
    forest->add(models[TERRAIN], texturedProgram, nullptr, textures[TEX_GRASS])
        .setKind(ObjectKind::Background).setLabel("teren");

    struct ClockSpot { float x, z, yaw; };
    const ClockSpot clockSpots[] = {
        { -4.0f,   6.0f, PI + 0.35f },
        {  7.0f,  -5.0f, PI - 0.60f },
        { -13.0f, -15.0f, PI + 0.90f },
    };
    const float clockHeight = 2.4f;
    for (const ClockSpot& c : clockSpots)
    {
        forest->add(models[CLOCK], clockProgram, placeY(c.x, terrain.at(c.x, c.z) + clockHeight, c.z, 1.0f, c.yaw)).setLabel("hodiny");
        forest->add(models[POST], basicProgram, makeComposite({
            std::make_shared<Translate>(glm::vec3(c.x, terrain.at(c.x, c.z), c.z)),
            std::make_shared<Rotate>(c.yaw, glm::vec3(0, 1, 0)),
            std::make_shared<Translate>(glm::vec3(0.0f, 0.0f, 0.15f)),
            std::make_shared<Scale>(clockHeight)
            })).setLabel("sloup");
    }

    const glm::vec2 keepOut[] = {
        { clockSpots[0].x, clockSpots[0].z }, { clockSpots[1].x, clockSpots[1].z },
        { clockSpots[2].x, clockSpots[2].z }, { 2.5f, 8.0f }, { 0.0f, 14.0f }
    };
    auto freeSpot = [&](float x, float z) {
        for (const glm::vec2& k : keepOut)
            if (glm::distance(glm::vec2(x, z), k) < 3.0f) return false;
        return true;
        };

    const int TREE_COUNT = 80;
    const int BUSH_COUNT = 40;
    const ModelId treeModels[] = { TREE_CONIFER_DARK, TREE_CONIFER_LIGHT, TREE_ROUND_MID, TREE_ROUND_LIGHT };
    const ModelId bushModels[] = { BUSH_DARK, BUSH_LIGHT };

    for (int i = 0; i < TREE_COUNT; ++i)
    {
        float x, z;
        do { x = random(-43.0f, 43.0f); z = random(-43.0f, 43.0f); } while (!freeSpot(x, z));
        forest->add(models[treeModels[rng() % 4]], basicProgram,
            placeY(x, terrain.at(x, z) - 0.05f, z, random(0.8f, 1.8f), random(0.0f, 2.0f * PI))).setLabel("strom");
    }
    for (int i = 0; i < BUSH_COUNT; ++i)
    {
        float x, z;
        do { x = random(-43.0f, 43.0f); z = random(-43.0f, 43.0f); } while (!freeSpot(x, z));
        forest->add(models[bushModels[rng() % 2]], basicProgram,
            placeY(x, terrain.at(x, z) - 0.05f, z, random(0.7f, 1.7f), random(0.0f, 2.0f * PI))).setLabel("ker");
    }

    forest->add(models[SUN_BALL], basicProgram, makeComposite({
        std::make_shared<Translate>(glm::vec3(30.0f, 60.0f, -80.0f)),     // above the hills of the terrain
        std::make_shared<DynamicRotate>(axisY, 0.4f),
        std::make_shared<DynamicScale>([](float t) {
            return glm::vec3(6.0f * (1.0f + 0.1f * std::sin(2.0f * t)));
        })
        })).setKind(ObjectKind::Background).setLabel("slunce");
    forest->add(models[SIGNATURE], basicProgram, placeY(2.5f, terrain.at(2.5f, 8.0f) + 0.5f, 8.0f, 1.2f, 0.0f)).setLabel("podpis");

    // models that can be inserted (V) or sent along a line (M) in the forest; the textured ones use the unlit
    // texture shader (the forest has no light), the procedural trees use the same "basic" shader as the rest
    forest->addSpawnable({ "Shrek", models[SHREK], texturedProgram, textures[TEX_SHREK], 1.0f, 0.0f });
    forest->addSpawnable({ "Fiona", models[FIONA], texturedProgram, textures[TEX_FIONA], 1.0f, 0.0f });
    forest->addSpawnable({ "kadibudka", models[TOILET], texturedProgram, textures[TEX_TOILET], 0.75f, 0.0f });
    forest->addSpawnable({ "jehlicnan", models[TREE_CONIFER_LIGHT], basicProgram, nullptr, 1.3f, 0.0f });
    forest->addSpawnable({ "listnac", models[TREE_ROUND_LIGHT], basicProgram, nullptr, 1.3f, 0.0f });
    forest->addSpawnable({ "ker", models[BUSH_LIGHT], basicProgram, nullptr, 1.0f, 0.0f });
    scenes.push_back(forest);

    Scene* signature = new Scene("Vlastni login");
    signature->add(models[SIGNATURE], basicProgram, place(0, 0, 0, 0.75f));
    signature->add(models[SPHERE], redProgram, place(0, -0.68f, 0, 0.14f));
    scenes.push_back(signature);


    // ---------------------------------------------------------------
    // Solar system with lighting: the Sun is the light source at the origin [0,0,0]
    // ---------------------------------------------------------------
    Scene* solar = new Scene("Slunecni soustava");
    solar->setLight(glm::vec3(0.0f, 0.0f, 0.0f));
    solar->setCameraStart(glm::vec3(0.0f, 0.0f, 3.4f), -PI / 2.0f, PI / 2.0f, 1.5f);

    // Sun - constant shader (uniformly visible, independent of light direction)
    solar->add(models[SUN_BALL], constantProgram, makeComposite({
        std::make_shared<DynamicRotate>(axisY, 0.4f),
        std::make_shared<Scale>(0.25f)
        }));

    // Planets on circular orbits (rotation around Z * translation by the orbit radius)
    auto planet = [&](ModelId id, ShaderProgram* program, float orbitRadius, float orbitSpeed,
        float phase, float size)
        {
            solar->add(models[id], program, makeComposite({
                std::make_shared<DynamicRotate>(axisZ, orbitSpeed, phase),
                std::make_shared<Translate>(glm::vec3(orbitRadius, 0.0f, 0.0f)),
                std::make_shared<Scale>(size)
                }));
        };
    planet(MERCURY, phongProgram, 0.45f, 1.6f, 0.5f, 0.04f);
    planet(VENUS, blinnProgram, 0.62f, 1.0f, 2.4f, 0.07f);
    planet(MARS, phongProgram, 1.00f, 0.35f, 4.0f, 0.06f);
    planet(JUPITER, blinnProgram, 1.30f, 0.20f, 1.0f, 0.16f);

    // Earth (Phong) + Moon (Blinn-Phong)
    CompositePtr earthOrbit = makeComposite({
        std::make_shared<DynamicRotate>(axisZ, 0.5f),
        std::make_shared<Translate>(glm::vec3(0.82f, 0.0f, 0.0f))
        });
    solar->add(models[EARTH], phongProgram, makeComposite({
        earthOrbit,
        std::make_shared<DynamicRotate>(axisY, 2.5f),
        std::make_shared<Scale>(0.09f)
        }));
    solar->add(models[MOON], blinnProgram, makeComposite({
        earthOrbit,
        std::make_shared<DynamicRotate>(axisZ, 3.0f),
        std::make_shared<Translate>(glm::vec3(0.17f, 0.0f, 0.0f)),
        std::make_shared<DynamicRotate>(axisY, 1.0f),
        std::make_shared<Scale>(0.035f)
        }));

    // Rockets (procedurally generated model, nose points to +Y; rotation around Z turns it along the orbit tangent).
    // 1) rocket orbits the Earth in a tilted plane
    solar->add(models[ROCKET], phongProgram, makeComposite({
        earthOrbit,
        std::make_shared<Rotate>(0.8f, glm::vec3(1, 0, 0)),
        std::make_shared<DynamicRotate>(axisZ, 3.0f),
        std::make_shared<Translate>(glm::vec3(0.26f, 0.0f, 0.0f)),
        std::make_shared<Scale>(0.07f)
        }));
    // 2) rocket orbits the Sun between Mars and Jupiter in a different plane
    solar->add(models[ROCKET], phongProgram, makeComposite({
        std::make_shared<Rotate>(0.5f, glm::vec3(1, 0, 0)),
        std::make_shared<DynamicRotate>(axisZ, 0.9f, 1.5f),
        std::make_shared<Translate>(glm::vec3(1.15f, 0.0f, 0.0f)),
        std::make_shared<Scale>(0.09f)
        }));

    solar->add(models[SIGNATURE], basicProgram, place(1.45f, -1.2f, 0.9f, 0.2f));
    scenes.push_back(solar);

    // ---------------------------------------------------------------
    // Test scene: four spheres, point light in the middle [0,0,0]
    // around the light: constant, Lambert, Phong, Blinn-Phong
    // ---------------------------------------------------------------
    Scene* spheres = new Scene("Ctyri koule: konstantni / Lambert / Phong / Blinn");
    spheres->setLight(glm::vec3(0.0f, 0.0f, 0.0f));
    {
        const glm::vec3 eye(0.0f, 8.0f, 3.0f);
        const glm::vec3 dir = glm::normalize(-eye);          // look at the origin
        spheres->setCameraStart(eye, std::atan2(dir.z, dir.x), std::acos(dir.y), 3.0f);
    }
    spheres->add(models[LIT_SPHERE], constantProgram, place(-3.0f, 0.0f, 0.0f, 1.0f));
    spheres->add(models[LIT_SPHERE], lambertProgram, place(0.0f, 0.0f, -3.0f, 1.0f));
    spheres->add(models[LIT_SPHERE], phongProgram, place(3.0f, 0.0f, 0.0f, 1.0f));
    spheres->add(models[LIT_SPHERE], blinnProgram, place(0.0f, 0.0f, 3.0f, 1.0f));
    spheres->add(models[LIGHT_MARKER], constantProgram, place(0.0f, 0.0f, 0.0f, 0.15f)); // light position marker
    scenes.push_back(spheres);

    Scene* clockScene = new Scene("Hodiny");
    clockScene->add(models[CLOCK], clockProgram, placeY(0, 0, 0, 0.9f, PI));
    clockScene->add(models[SIGNATURE], basicProgram, place(0.68f, -0.88f, -0.95f, 0.14f));
    scenes.push_back(clockScene);

    // ---------------------------------------------------------------
    // 1) Normal conversion: left WRONG (mat3(M) * n), right CORRECT (transpose(inverse(mat3(M))) * n).
    //    Non-uniformly scaled ellipsoids: the wrong normal is not perpendicular to the surface,
    //    so both the diffuse shading and the highlight are wrong.
    // ---------------------------------------------------------------
    Scene* normals = new Scene("Normaly: vlevo CHYBNE, vpravo SPRAVNE");
    normals->setLight(glm::vec3(0.0f, 2.5f, 3.0f));
    {
        const glm::vec3 eye(0.0f, 0.0f, 7.0f);
        normals->setCameraStart(eye, -PI / 2.0f, PI / 2.0f, 3.0f);
    }
    auto ellipsoid = [&](float x) {
        return makeComposite({
            std::make_shared<Translate>(glm::vec3(x, 0.0f, 0.0f)),
            std::make_shared<Rotate>(0.6f, axisZ),
            std::make_shared<Scale>(glm::vec3(1.6f, 0.5f, 0.8f))   // non-uniform scale
            });
        };
    normals->add(models[LIT_SPHERE], phongWrongNormalsProgram, ellipsoid(-2.6f));   // wrong normals
    normals->add(models[LIT_SPHERE], phongProgram, ellipsoid(2.6f));                // correct normals (lit.vert)
    normals->add(models[LIGHT_MARKER], constantProgram, place(0.0f, 2.5f, 3.0f, 0.12f));
    scenes.push_back(normals);

    // ---------------------------------------------------------------
    // 2) Far side of the ball, shininess = 1, light placed BEHIND the balls:
    //    left WRONG (specular term also on the far side), right CORRECT (clipped by diff > 0)
    // ---------------------------------------------------------------
    Scene* backSide = new Scene("Odvracena strana: vlevo CHYBNE (presvit), vpravo SPRAVNE (orezano)");
    backSide->setLight(glm::vec3(0.0f, 0.0f, -3.0f));
    {
        const glm::vec3 eye(0.0f, 0.0f, 7.0f);
        backSide->setCameraStart(eye, -PI / 2.0f, PI / 2.0f, 3.0f);
    }
    backSide->add(models[LIT_SPHERE], phongLeakProgram, place(-1.6f, 0.0f, 0.0f, 1.0f));   // no clipping
    backSide->add(models[LIT_SPHERE], phongClipProgram, place(1.6f, 0.0f, 0.0f, 1.0f));    // clipped
    backSide->add(models[LIGHT_MARKER], constantProgram, place(0.0f, 0.0f, -3.0f, 0.12f));
    scenes.push_back(backSide);

    // ---------------------------------------------------------------
    // 3) Night forest with ONE point light (firefly / lantern).
    //    - the light is attenuated: 1 / (kc + kl * d + kq * d^2) -> only its close surroundings are lit,
    //      the intensity keeps falling with the distance
    //    - the rest of the forest stays almost dark (very weak ambient term Ia + distance fog)
    //    - materials: matte ground and bushes (weak specular), trees slightly shinier
    // ---------------------------------------------------------------
    Scene* night = new Scene("Nocni les - svetluska");
    night->setCameraStart(glm::vec3(0.0f, 1.7f, 14.0f), -PI / 2.0f, PI / 2.0f, 4.0f);
    night->setFreeLook(true);
    night->setClearColor(glm::vec3(0.004f, 0.006f, 0.012f));   // almost black night, same as the fog color

    // the light hovers slowly above the ground in a small clearing in front of the camera
    const glm::vec3 clearing(0.0f, 0.0f, 7.0f);
    const auto fireflyPath = [clearing](float t) {
        return clearing + glm::vec3(1.2f * std::sin(0.35f * t), 1.2f + 0.25f * std::sin(1.1f * t), 1.0f * std::cos(0.5f * t));
        };
    night->setLight(fireflyPath(0.0f), glm::vec3(1.0f, 0.85f, 0.45f) * 3.0f);   // warm yellow light (Id, Is)
    night->setLightPath(fireflyPath);
    // kc = 1, kl = 0.7, kq = 1.8: strong near the source, ~10 % at 2 m, ~3 % at 3 m, ~1 % at 7 m
    night->setLightAttenuation(glm::vec3(1.0f, 0.7f, 1.8f));

    night->add(models[NIGHT_GROUND], nightMatteProgram, makeComposite({ std::make_shared<Scale>(45.0f) }));

    std::mt19937 nightRng(7);   // fixed seed -> the same forest every run
    auto nightRandom = [&nightRng](float lo, float hi) {
        return std::uniform_real_distribution<float>(lo, hi)(nightRng);
        };
    const ModelId nightTrees[] = { NIGHT_CONIFER_DARK, NIGHT_CONIFER_LIGHT, NIGHT_ROUND_MID, NIGHT_ROUND_LIGHT };
    const ModelId nightBushes[] = { NIGHT_BUSH_DARK, NIGHT_BUSH_LIGHT };

    // trees and bushes standing around the light - their trunks and the ground between them get lit by it
    for (int i = 0; i < 8; ++i)
    {
        const float angle = 2.0f * PI * i / 8.0f + nightRandom(-0.2f, 0.2f);
        const float radius = nightRandom(3.0f, 5.5f);
        night->add(models[nightTrees[nightRng() % 4]], nightTreeProgram,
            placeY(clearing.x + radius * std::cos(angle), 0.0f, clearing.z + radius * std::sin(angle),
                nightRandom(1.2f, 2.0f), nightRandom(0.0f, 2.0f * PI)));
    }
    for (int i = 0; i < 6; ++i)
    {
        const float angle = 2.0f * PI * i / 6.0f + nightRandom(-0.3f, 0.3f);
        const float radius = nightRandom(2.2f, 4.0f);
        night->add(models[nightBushes[nightRng() % 2]], nightMatteProgram,
            placeY(clearing.x + radius * std::cos(angle), 0.0f, clearing.z + radius * std::sin(angle),
                nightRandom(0.7f, 1.3f), nightRandom(0.0f, 2.0f * PI)));
    }

    // the rest of the forest (dense, but almost invisible in the dark)
    auto nightFreeSpot = [&](float x, float z) {
        return glm::distance(glm::vec2(x, z), glm::vec2(clearing.x, clearing.z)) > 3.0f     // keep the clearing free
            && glm::distance(glm::vec2(x, z), glm::vec2(0.0f, 14.0f)) > 2.5f;               // and the camera start
        };
    for (int i = 0; i < 140; ++i)
    {
        float x, z;
        do { x = nightRandom(-22.0f, 22.0f); z = nightRandom(-22.0f, 22.0f); } while (!nightFreeSpot(x, z));
        night->add(models[nightTrees[nightRng() % 4]], nightTreeProgram,
            placeY(x, 0.0f, z, nightRandom(1.0f, 2.2f), nightRandom(0.0f, 2.0f * PI)));
    }
    for (int i = 0; i < 80; ++i)
    {
        float x, z;
        do { x = nightRandom(-22.0f, 22.0f); z = nightRandom(-22.0f, 22.0f); } while (!nightFreeSpot(x, z));
        night->add(models[nightBushes[nightRng() % 2]], nightMatteProgram,
            placeY(x, 0.0f, z, nightRandom(0.7f, 1.7f), nightRandom(0.0f, 2.0f * PI)));
    }

    // the firefly itself - a small glowing ball (constant shader) following the same path as the light
    night->add(models[FIREFLY], constantProgram, makeComposite({
        std::make_shared<DynamicTranslate>(fireflyPath),
        std::make_shared<Scale>(0.06f)
        }));
    scenes.push_back(night);

    // camera start given by its position and the point it looks at -> spherical angles fi, alpha
    auto cameraStart = [](Scene* scene, const glm::vec3& eye, const glm::vec3& target, float speed) {
        const glm::vec3 dir = glm::normalize(target - eye);
        scene->setCameraStart(eye, std::atan2(dir.z, dir.x), std::acos(dir.y), speed);
        };

    // ---------------------------------------------------------------
    // 11) Textures (T): Shrek, Fiona and the outhouse - several OBJ models, each with its own texture,
    //     wooden ground with a repeated texture (uv > 1, GL_REPEAT) and a skybox (cube map) around the scene.
    // ---------------------------------------------------------------
    Scene* textured = new Scene("Textury - Shrek, Fiona a skybox");
    textured->setFreeLook(true);
    cameraStart(textured, glm::vec3(0.0f, 1.6f, 5.5f), glm::vec3(0.0f, 1.0f, 0.0f), 3.0f);
    textured->setLight(glm::vec3(3.0f, 6.0f, 5.0f));
    textured->setSkybox(skybox);
    textured->add(models[WOOD_PLANE], texturedPhongProgram, makeComposite({ std::make_shared<Scale>(6.0f) }), textures[TEX_WOOD])
        .setKind(ObjectKind::Background).setLabel("podlaha");
    textured->add(models[SHREK], texturedPhongProgram, placeY(-1.1f, 0.0f, 0.0f, 1.0f, 0.3f), textures[TEX_SHREK]).setLabel("Shrek");
    textured->add(models[FIONA], texturedPhongProgram, placeY(1.0f, 0.0f, 0.2f, 1.0f, -0.3f), textures[TEX_FIONA]).setLabel("Fiona");
    textured->add(models[TOILET], texturedPhongProgram, placeY(0.0f, 0.0f, -2.6f, 0.75f, 0.0f), textures[TEX_TOILET]).setLabel("kadibudka");
    // the same model + texture once more, rotating and drawn with the texture-only shader (no lighting)
    textured->add(models[SHREK], texturedProgram, makeComposite({
        std::make_shared<Translate>(glm::vec3(3.4f, 0.0f, -1.5f)),
        std::make_shared<DynamicRotate>(axisY, 0.8f),
        std::make_shared<Scale>(0.6f)
        }), textures[TEX_SHREK]);
    textured->add(models[SIGNATURE], basicProgram, placeY(-3.0f, 0.3f, 1.5f, 0.8f, 0.4f)).setLabel("podpis");
    textured->addSpawnable({ "Shrek", models[SHREK], texturedPhongProgram, textures[TEX_SHREK], 1.0f, 0.0f });
    textured->addSpawnable({ "Fiona", models[FIONA], texturedPhongProgram, textures[TEX_FIONA], 1.0f, 0.0f });
    textured->addSpawnable({ "kadibudka", models[TOILET], texturedPhongProgram, textures[TEX_TOILET], 0.75f, 0.0f });
    texturesScene = static_cast<int>(scenes.size());
    scenes.push_back(textured);

    // ---------------------------------------------------------------
    // 12) Classroom EB408 (U): room + door + whiteboard (with a ZPG topic) + desks and chairs,
    //     extra models: Shrek (teacher), Fiona, globe (Earth) on the teacher's desk, clock with the real time.
    //     The room is 7.6 x 7.3 m, floor y = 0, ceiling ~3.1 m; windows are in the wall x = +3.7 (skybox behind them).
    // ---------------------------------------------------------------
    Scene* classroom = new Scene("Ucebna EB408");
    classroom->setFreeLook(true);
    cameraStart(classroom, CLASSROOM_TOUR[0].eye, CLASSROOM_TOUR[0].target, 2.0f);
    classroom->setLight(glm::vec3(0.0f, 2.9f, 3.8f));                     // ceiling light in the middle of the room
    classroom->setLightAttenuation(glm::vec3(1.0f, 0.05f, 0.02f));        // weak attenuation
    classroom->setSkybox(skybox);                                          // visible through the windows
    classroom->add(models[EB408_ROOM], texturedPhongProgram, nullptr, textures[TEX_EB408])
        .setKind(ObjectKind::Background).setLabel("ucebna EB408");
    // door into the opening in the back wall (x -3.5 .. -2.41, height 2.38 m)
    classroom->add(models[DOOR], texturedPhongProgram, placeY(-2.44f, 0.0f, 7.79f, 1.0f, 0.0f), textures[TEX_DOOR]).setLabel("dvere");
    // whiteboard on the long wall opposite the windows (the model already faces +X). The wall is slightly skewed
    // (x = -3.91 at the back, -3.75 at the front), so the board is turned by -0.022 rad to lie flat on it.
    classroom->add(models[WHITEBOARD], texturedPhongProgram, placeY(-3.835f, 0.0f, 3.75f, 1.0f, -0.022f), textures[TEX_WHITEBOARD]).setLabel("tabule");

    // student desks: 3 rows facing the whiteboard (-X), 3 desks per row, 2 chairs per desk
    const float rowX[] = { -1.2f, 0.5f, 2.2f };
    const float deskZ[] = { 1.45f, 3.35f, 5.25f };
    for (float x : rowX)
    {
        for (float z : deskZ)
        {
            classroom->add(models[TABLE], texturedPhongProgram, placeY(x, 0.0f, z, 1.0f, PI / 2.0f), textures[TEX_TABLE]).setLabel("lavice");
            for (float dz : { -0.45f, 0.45f })
                classroom->add(models[CHAIR], texturedPhongProgram, placeY(x + 0.65f, 0.0f, z + dz, 1.0f, -PI / 2.0f), textures[TEX_CHAIR]).setLabel("zidle");
        }
    }
    // teacher's desk next to the board + chair facing the students
    classroom->add(models[TABLE], texturedPhongProgram, placeY(-2.75f, 0.0f, 1.4f, 1.0f, PI / 2.0f), textures[TEX_TABLE]).setLabel("katedra");
    classroom->add(models[CHAIR], texturedPhongProgram, placeY(-3.4f, 0.0f, 1.4f, 1.0f, PI / 2.0f), textures[TEX_CHAIR]).setLabel("zidle ucitele");

    // extra models
    classroom->add(models[EARTH], phongProgram, makeComposite({              // rotating globe on the teacher's desk
        std::make_shared<Translate>(glm::vec3(-2.75f, 0.79f, 2.0f)),
        std::make_shared<DynamicRotate>(axisY, 0.6f),
        std::make_shared<Scale>(0.12f)
        })).setLabel("globus");
    classroom->add(models[SHREK], texturedPhongProgram, placeY(-3.0f, 0.0f, 5.6f, 0.85f, PI / 2.0f), textures[TEX_SHREK]).setLabel("Shrek");   // "teacher"
    classroom->add(models[FIONA], texturedPhongProgram, placeY(3.1f, 0.0f, 1.0f, 0.95f, -PI / 2.0f), textures[TEX_FIONA]).setLabel("Fiona");   // by the windows
    classroom->add(models[CLOCK], clockProgram, placeY(1.0f, 2.6f, 7.44f, 0.3f, 0.0f)).setLabel("hodiny");   // wall clock (real time)

    // models that can be inserted (V) or sent along a line (M) in the classroom
    classroom->addSpawnable({ "Shrek", models[SHREK], texturedPhongProgram, textures[TEX_SHREK], 0.85f, 0.0f });
    classroom->addSpawnable({ "Fiona", models[FIONA], texturedPhongProgram, textures[TEX_FIONA], 0.95f, 0.0f });
    classroom->addSpawnable({ "zidle", models[CHAIR], texturedPhongProgram, textures[TEX_CHAIR], 1.0f, 0.0f });
    classroom->addSpawnable({ "lavice", models[TABLE], texturedPhongProgram, textures[TEX_TABLE], 1.0f, 0.0f });
    classroom->addSpawnable({ "globus", models[EARTH], phongProgram, nullptr, 0.12f, 0.12f });   // ball: origin in the centre -> lifted by its radius
    classroomScene = static_cast<int>(scenes.size());
    scenes.push_back(classroom);

    activeScene = classroomScene;   // the application starts directly in the classroom
}

// Automatic camera flight through the classroom (P key) - used for recording the video.
// The camera moves along a closed Catmull-Rom spline through the key points (position and look-at point).
void Application::updateTour(float deltaTime)
{
    tourTime += deltaTime;
    const float total = TOUR_SEGMENT_SECONDS * TOUR_KEY_COUNT;
    tourTime = std::fmod(tourTime, total);

    const float segment = tourTime / TOUR_SEGMENT_SECONDS;
    const int i = static_cast<int>(segment);
    float t = segment - static_cast<float>(i);
    t = t * t * (3.0f - 2.0f * t);   // smoothstep - the camera slows down at every key point

    auto key = [](int index) -> const TourKey& {
        return CLASSROOM_TOUR[(index % TOUR_KEY_COUNT + TOUR_KEY_COUNT) % TOUR_KEY_COUNT];
        };
    const glm::vec3 eye = catmullRom(key(i - 1).eye, key(i).eye, key(i + 1).eye, key(i + 2).eye, t);
    const glm::vec3 target = catmullRom(key(i - 1).target, key(i).target, key(i + 1).target, key(i + 2).target, t);
    camera.lookAt(eye, target);
}

void Application::updateTitle()
{
    std::string title = "ZPG - " + scenes[activeScene]->getName();
    if (activeScene == 0)
        title += translateFirst ? " | poradi: posun, rotace (T*R)"
        : " | poradi: rotace, posun (R*T)";
    if (activeScene == classroomScene)
        title += tourActive ? " | PROHLIDKA (P = stop)" : " | P = automaticka prohlidka";
    // show the current resize mode (toggled with the R key)
    title += resizeCorrect ? " | okno: spravne (R)" : " | okno: CHYBNE (R)";
    title += " | T textury, U ucebna";

    // interaction: mode (I / V / M), the model to insert (N), selected object
    const char* modeText = mode == InteractionMode::Select ? "identifikace" : mode == InteractionMode::Place ? "vkladani" : "pohyblivy model";
    title += std::string(" | rezim [I/V/M]: ") + modeText;
    const std::vector<Spawnable>& palette = scenes[activeScene]->getPalette();
    if (!palette.empty() && mode != InteractionMode::Select)
        title += " | model [N]: " + palette[paletteIndex % palette.size()].name;
    if (selectedId != 0)
    {
        const DrawableObject* selected = scenes[activeScene]->find(selectedId);
        if (selected) title += " | vybran ID " + std::to_string(selectedId) + " (" + selected->getLabel() + ")";
    }
    if (hits > 0) title += " | zasahy: " + std::to_string(hits);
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
        tourActive = false;               // switching the scene stops the automatic tour
        const Scene* scene = scenes[activeScene];
        camera.setPose(scene->getCameraEye(), scene->getCameraFi(), scene->getCameraAlpha());
        moveSpeed = scene->getMoveSpeed();
        applyLight(*scene, static_cast<float>(glfwGetTime()));
        applyCursorMode();                // hidden cursor (free look) / visible cursor
        std::cout << "Aktivni scena: " << activeScene + 1 << " - "
            << scenes[activeScene]->getName() << std::endl;
        updateTitle();
    }
}

void Application::processInput()
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);

    const int sceneCount = static_cast<int>(scenes.size());
    static bool previous[10] = {};
    for (int i = 0; i < sceneCount && i < 10; ++i)
    {
        // scenes 1-9 are on keys 1-9, scene 10 is on key 0 (textures = T, classroom = U, see below)
        const int key = (i < 9) ? GLFW_KEY_1 + i : GLFW_KEY_0;
        bool pressed = glfwGetKey(window, key) == GLFW_PRESS;
        if (pressed && !previous[i]) setScene(i);
        previous[i] = pressed;
    }

    // U: direct switch to the classroom EB408, T: direct switch to the texture scene (Shrek, Fiona, skybox)
    static bool classroomKeyPrevious = false;
    const bool classroomKey = glfwGetKey(window, GLFW_KEY_U) == GLFW_PRESS;
    if (classroomKey && !classroomKeyPrevious && classroomScene >= 0)
        setScene(classroomScene);
    classroomKeyPrevious = classroomKey;

    static bool texturesKeyPrevious = false;
    const bool texturesKey = glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS;
    if (texturesKey && !texturesKeyPrevious && texturesScene >= 0)
        setScene(texturesScene);
    texturesKeyPrevious = texturesKey;

    // Interaction: TAB = cursor / free look, I = identification, V = inserting, M = moving model, N = next model,
    // X / Delete = delete the selected object, C = cancel the first point of the line
    if (keyTriggered(GLFW_KEY_TAB)) toggleCursorMode();
    if (keyTriggered(GLFW_KEY_I)) setMode(InteractionMode::Select);
    if (keyTriggered(GLFW_KEY_V)) setMode(InteractionMode::Place);
    if (keyTriggered(GLFW_KEY_M)) setMode(InteractionMode::Path);
    if (keyTriggered(GLFW_KEY_N)) cycleModel();
    const bool deleteX = keyTriggered(GLFW_KEY_X);
    const bool deleteDel = keyTriggered(GLFW_KEY_DELETE);
    if (deleteX || deleteDel) deleteSelected();
    if (keyTriggered(GLFW_KEY_C)) { cancelPath(); }

    // P: start / stop the automatic tour through the classroom (for the video)
    static bool tourKeyPrevious = false;
    const bool tourKey = glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS;
    if (tourKey && !tourKeyPrevious && activeScene == classroomScene)
    {
        tourActive = !tourActive;
        tourTime = 0.0f;
        std::cout << (tourActive ? "Prohlidka ucebny: START" : "Prohlidka ucebny: STOP") << std::endl;
        updateTitle();
    }
    tourKeyPrevious = tourKey;

    const double now = glfwGetTime();
    const float deltaTime = static_cast<float>(now - lastFrameTime);
    const float step = moveSpeed * deltaTime;
    lastFrameTime = now;

    if (tourActive && activeScene == classroomScene)
    {
        updateTour(deltaTime);       // the camera is driven by the tour, WASD is ignored
    }
    else
    {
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

    // R: toggle between correct and wrong viewport / projection update on window resize
    static bool resizeKeyPrevious = false;
    const bool resizeKey = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
    if (resizeKey && !resizeKeyPrevious)
    {
        resizeCorrect = !resizeCorrect;
        std::cout << (resizeCorrect ? "Zmena velikosti okna: SPRAVNE (viewport + perspektiva)"
            : "Zmena velikosti okna: CHYBNE (jen viewport, perspektiva se neaktualizuje)") << std::endl;
        // when switching back to the correct mode, apply the current window size immediately
        if (resizeCorrect) onFramebufferResized(framebufferWidth, framebufferHeight);
        updateTitle();
    }
    resizeKeyPrevious = resizeKey;

    static bool spacePrevious = false;
    bool space = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    if (space && !spacePrevious && triangleTransform)
    {
        triangleTransform->swap(0, 1);
        translateFirst = !translateFirst;
        std::cout << (translateFirst ? "Poradi: posun, rotace (T*R)"
            : "Poradi: rotace, posun (R*T)") << std::endl;
        updateTitle();
    }
    spacePrevious = space;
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
        if (!scenes.empty())
        {
            const float time = static_cast<float>(glfwGetTime());
            applyLight(*scenes[activeScene], time);    // the light can move (firefly), so update it every frame
            scenes[activeScene]->draw(time);   // every object writes its id into the stencil buffer
            handlePick();                      // click: read the stencil (id) and depth under the cursor
            drawSelection(time);               // outline of the selected object
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    window = nullptr;
    glfwTerminate();
}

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
        std::cout << "V teto scene je kurzor videt porad (prave tlacitko = rozhlizeni)." << std::endl;
        return;
    }
    cursorMode = !cursorMode;
    applyCursorMode();
    std::cout << (cursorMode ? "Kurzor: viditelny (klikani; rozhlizeni = prave tlacitko)"
        : "Kurzor: skryty (volny pohled mysi)") << std::endl;
    updateTitle();
}

void Application::setMode(InteractionMode newMode)
{
    cancelPath();
    mode = newMode;
    // clicking needs the cursor, so a free look scene switches to the cursor mode automatically
    if (scenes[activeScene]->isFreeLook() && !cursorMode)
    {
        cursorMode = true;
        applyCursorMode();
    }
    switch (mode)
    {
    case InteractionMode::Select: std::cout << "Rezim: IDENTIFIKACE (klik = vyber objektu, klik na pohyblivy model = smazani)" << std::endl; break;
    case InteractionMode::Place:  std::cout << "Rezim: VKLADANI (klik = vlozeni modelu do bodu pod kurzorem)" << std::endl; break;
    case InteractionMode::Path:   std::cout << "Rezim: POHYBLIVY MODEL (klik = bod A, dalsi klik = bod B)" << std::endl; break;
    }
    updateTitle();
}

void Application::cycleModel()
{
    const std::vector<Spawnable>& palette = scenes[activeScene]->getPalette();
    if (palette.empty())
    {
        std::cout << "V teto scene nejsou modely k vkladani." << std::endl;
        return;
    }
    paletteIndex = (paletteIndex + 1) % static_cast<int>(palette.size());
    std::cout << "Model k vkladani: " << palette[paletteIndex].name << std::endl;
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
        std::cout << "Neni vybran zadny objekt (rezim I, klik na objekt)." << std::endl;
        return;
    }
    if (object->getKind() == ObjectKind::Background)
    {
        std::cout << "Objekt \"" << object->getLabel() << "\" (ID " << selectedId << ") je pozadi sceny a nelze ho smazat." << std::endl;
        return;
    }
    std::cout << "Smazan objekt ID " << selectedId << " (" << object->getLabel() << ")" << std::endl;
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
        std::cout << "Klik: stencil = 0 -> zadny objekt (obloha / pozadi)" << std::endl;
        return;
    }
    DrawableObject* object = scene.find(index);
    if (!object)
    {
        selectedId = 0;
        return;
    }
    if (object->getKind() == ObjectKind::Marker) return;   // the marker of the point A is not an object to select

    std::printf("Klik: stencil = %u -> objekt ID %u (%s), svetove souradnice bodu [%.2f, %.2f, %.2f]\n",
        index, object->getId(), object->getLabel().c_str(), world.x, world.y, world.z);

    if (object->getKind() == ObjectKind::Moving)
    {
        // interaction with a moving model: it is hit and deleted
        ++hits;
        std::cout << "ZASAH! Pohyblivy model \"" << object->getLabel() << "\" (ID " << index << ") byl smazan. Zasahu celkem: "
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
        std::cout << "V teto scene nelze vkladat modely (zkus ucebnu U, les 3 nebo textury T)." << std::endl;
        return;
    }
    if (!hit)
    {
        std::cout << "Klik mimo objekty (obloha) - nemam kam model vlozit." << std::endl;
        return;
    }
    if (!scene.hasFreeId())
    {
        std::cout << "Scena uz ma 255 objektu (limit 8bitoveho stencil bufferu) - nejaky smaz (X)." << std::endl;
        return;
    }

    const Spawnable& item = palette[paletteIndex % palette.size()];
    const glm::vec3 eye = camera.getPosition();
    const float yaw = std::atan2(eye.x - world.x, eye.z - world.z);    // the model looks (+Z) to the camera
    DrawableObject& object = scene.add(item.model, item.program,
        placeY(world.x, world.y + item.yOffset, world.z, item.scale, yaw), item.texture);
    object.setKind(ObjectKind::Placed).setLabel(item.name);
    selectedId = object.getId();
    std::printf("Vlozen model \"%s\" jako objekt ID %u do bodu [%.2f, %.2f, %.2f]\n",
        item.name.c_str(), object.getId(), world.x, world.y, world.z);
}

// M mode: the first click chooses the point A, the second the point B; the model then moves along the line
//     X(t) = A + t (B - A),  t in <0, 1>
void Application::pickPath(Scene& scene, bool hit, const glm::vec3& world)
{
    const std::vector<Spawnable>& palette = scene.getPalette();
    if (palette.empty())
    {
        std::cout << "V teto scene nelze vkladat modely (zkus ucebnu U, les 3 nebo textury T)." << std::endl;
        return;
    }
    if (!hit)
    {
        std::cout << "Klik mimo objekty (obloha) - bod musi lezet na nejakem povrchu." << std::endl;
        return;
    }

    if (!hasPointA)
    {
        if (!scene.hasFreeId())
        {
            std::cout << "Scena uz ma 255 objektu (limit 8bitoveho stencil bufferu) - nejaky smaz (X)." << std::endl;
            return;
        }
        pointA = world;
        hasPointA = true;
        pathScene = activeScene;
        DrawableObject& marker = scene.add(models[LIGHT_MARKER], basicProgram, makeComposite({
            std::make_shared<Translate>(world + glm::vec3(0.0f, 0.06f, 0.0f)),
            std::make_shared<Scale>(0.08f) }));
        marker.setKind(ObjectKind::Marker).setLabel("bod A");
        markerId = marker.getId();
        std::printf("Bod A: [%.2f, %.2f, %.2f] - ted klikni na bod B\n", world.x, world.y, world.z);
        return;
    }

    const glm::vec3 a = pointA;
    const glm::vec3 b = world;
    cancelPath();                                    // removes the marker (and frees its id)
    if (glm::distance(a, b) < MIN_LINE_LENGTH)
    {
        std::cout << "Body A a B jsou prilis blizko, zadej bod A znovu." << std::endl;
        return;
    }

    const Spawnable& item = palette[paletteIndex % palette.size()];
    const glm::vec3 lift(0.0f, item.yOffset, 0.0f);
    auto motion = std::make_shared<LineMotion>(a + lift, b + lift, MOVING_SPEED, static_cast<float>(glfwGetTime()), item.scale);
    DrawableObject& object = scene.add(item.model, item.program, motion, item.texture);
    object.setKind(ObjectKind::Moving).setLabel(item.name + " (pohyblivy)");
    std::printf("Pohyblivy model \"%s\" (ID %u): A [%.2f, %.2f, %.2f] -> B [%.2f, %.2f, %.2f], delka %.2f m. Klikni na nej (rezim I)!\n",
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
    std::cout << "\n=== Interakce se scenou ===\n"
        << "  TAB      kurzor / volny pohled (ve scenach s volnym pohledem; prave tlacitko = rozhlizeni)\n"
        << "  I        rezim IDENTIFIKACE: klik = vyber objektu (ID ze stencil bufferu), klik na pohyblivy model = smazani\n"
        << "  V        rezim VKLADANI: klik = vlozeni modelu do bodu pod kurzorem (unProject)\n"
        << "  M        rezim POHYBLIVY MODEL: klik = bod A, klik = bod B, model se pohybuje po usecce A-B\n"
        << "  N        dalsi model k vkladani    X / Delete  smazat vybrany objekt    C  zrusit bod A\n"
        << "  Sceny s vkladanim: U ucebna, 3 les, T textury\n" << std::endl;
}
