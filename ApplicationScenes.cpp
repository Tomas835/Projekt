/**
 * @file ApplicationScenes.cpp
 *
 * @brief Application - creation of all scenes (one method per scene)
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/

#include "Application.h"
#include "ResourceIds.h"
#include <cmath>
#include <random>

namespace
{
    const glm::vec3 axisY(0, 1, 0);
    const glm::vec3 axisZ(0, 0, 1);

    // camera start given by its position and the point it looks at -> spherical angles fi, alpha
    void cameraStart(Scene* scene, const glm::vec3& eye, const glm::vec3& target, float speed)
    {
        const glm::vec3 dir = glm::normalize(target - eye);
        scene->setCameraStart(eye, std::atan2(dir.z, dir.x), std::acos(dir.y), speed);
    }
}

void Application::createScenes()
{
    terrain.load("models/teren/teren.obj");   // heights for placing the objects on the hills

    createTriangleScene();
    createBallScene();
    createForestScene();
    createLoginScene();
    createSolarSystemScene();
    createSpheresScene();
    createClockScene();
    createNormalsScene();
    createFarSideScene();
    createNightForestScene();
    createTexturesScene();
    createGameScene();
    createClassroomScene();
    createBezierScene();

    activeScene = 0;
}

void Application::createTriangleScene()
{
    Scene* triangle = new Scene("Triangle");
    triangleTransform = makeComposite({
        std::make_shared<Translate>(glm::vec3(0.5f, 0.0f, 0.0f)),
        std::make_shared<DynamicRotate>(axisZ, 1.2f),
        std::make_shared<Scale>(0.45f)
        });
    translateFirst = true;
    triangle->add(models[TRIANGLE], basicProgram, triangleTransform);
    triangle->add(models[SQUARE], basicProgram, place(-0.55f, 0.35f, 0.0f, 0.4f));   // square with the yellow vertex
    triangle->add(models[SPHERE], redProgram, place(0, 0, -0.5f, 0.03f));
    triangle->add(models[SIGNATURE], basicProgram, place(0.68f, -0.78f, -0.9f, 0.18f));
    scenes.push_back(triangle);
}

void Application::createBallScene()
{
    Scene* ball = new Scene("Ball");
    ball->add(models[SPHERE], redProgram, place(0, 0, 0, 0.75f));
    ball->add(models[SIGNATURE], basicProgram, place(0.68f, -0.78f, -0.9f, 0.18f));
    scenes.push_back(ball);
}

void Application::createForestScene()
{
    Scene* forest = new Scene("Forest");
    forest->setCameraStart(glm::vec3(0.0f, terrain.at(0.0f, 14.0f) + 1.7f, 14.0f), -PI / 2.0f, PI / 2.0f, 4.0f);
    forest->setFreeLook(false);   // cursor stays free, look around with the right mouse button
    std::mt19937 rng(34);
    auto random = [&rng](float lo, float hi) {
        return std::uniform_real_distribution<float>(lo, hi)(rng);
        };

    // the ground is the terrain model with the grass texture (unlit textured shader - the forest has no light)
    forest->add(models[TERRAIN], texturedProgram, nullptr, textures[TEX_GRASS])
        .setKind(ObjectKind::Background).setLabel("terrain");

    struct ClockSpot { float x, z, yaw; };
    const ClockSpot clockSpots[] = {
        { -4.0f,   6.0f, PI + 0.35f },
        {  7.0f,  -5.0f, PI - 0.60f },
        { -13.0f, -15.0f, PI + 0.90f },
    };
    const float clockHeight = 2.4f;
    for (const ClockSpot& c : clockSpots)
    {
        forest->add(models[CLOCK], clockProgram, placeY(c.x, terrain.at(c.x, c.z) + clockHeight, c.z, 1.0f, c.yaw)).setLabel("clock");
        forest->add(models[POST], basicProgram, makeComposite({
            std::make_shared<Translate>(glm::vec3(c.x, terrain.at(c.x, c.z), c.z)),
            std::make_shared<Rotate>(c.yaw, glm::vec3(0, 1, 0)),
            std::make_shared<Translate>(glm::vec3(0.0f, 0.0f, 0.15f)),
            std::make_shared<Scale>(clockHeight)
            })).setLabel("post");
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
            placeY(x, terrain.at(x, z) - 0.05f, z, random(0.8f, 1.8f), random(0.0f, 2.0f * PI))).setLabel("tree");
    }
    for (int i = 0; i < BUSH_COUNT; ++i)
    {
        float x, z;
        do { x = random(-43.0f, 43.0f); z = random(-43.0f, 43.0f); } while (!freeSpot(x, z));
        forest->add(models[bushModels[rng() % 2]], basicProgram,
            placeY(x, terrain.at(x, z) - 0.05f, z, random(0.7f, 1.7f), random(0.0f, 2.0f * PI))).setLabel("bush");
    }

    forest->add(models[SUN_BALL], basicProgram, makeComposite({
        std::make_shared<Translate>(glm::vec3(30.0f, 60.0f, -80.0f)),     // above the hills of the terrain
        std::make_shared<DynamicRotate>(axisY, 0.4f),
        std::make_shared<DynamicScale>([](float t) {
            return glm::vec3(6.0f * (1.0f + 0.1f * std::sin(2.0f * t)));
        })
        })).setKind(ObjectKind::Background).setLabel("sun");
    forest->add(models[SIGNATURE], basicProgram, placeY(2.5f, terrain.at(2.5f, 8.0f) + 0.5f, 8.0f, 1.2f, 0.0f)).setLabel("signature");

    // models that can be inserted (V) or sent along a line (M) in the forest; the textured ones use the unlit
    // texture shader (the forest has no light), the procedural trees use the same "basic" shader as the rest
    forest->addSpawnable({ "Shrek", models[SHREK], texturedProgram, textures[TEX_SHREK], 1.0f, 0.0f });
    forest->addSpawnable({ "Fiona", models[FIONA], texturedProgram, textures[TEX_FIONA], 1.0f, 0.0f });
    forest->addSpawnable({ "outhouse", models[TOILET], texturedProgram, textures[TEX_TOILET], 0.75f, 0.0f });
    forest->addSpawnable({ "conifer", models[TREE_CONIFER_LIGHT], basicProgram, nullptr, 1.3f, 0.0f });
    forest->addSpawnable({ "broadleaf", models[TREE_ROUND_LIGHT], basicProgram, nullptr, 1.3f, 0.0f });
    forest->addSpawnable({ "bush", models[BUSH_LIGHT], basicProgram, nullptr, 1.0f, 0.0f });
    scenes.push_back(forest);
}

void Application::createLoginScene()
{
    Scene* signature = new Scene("Own login");
    signature->add(models[SIGNATURE], basicProgram, place(0, 0, 0, 0.75f));
    signature->add(models[SPHERE], redProgram, place(0, -0.68f, 0, 0.14f));
    scenes.push_back(signature);
}

void Application::createSolarSystemScene()
{
    // ---------------------------------------------------------------
    // Solar system with lighting: the Sun is the light source at the origin [0,0,0]
    // ---------------------------------------------------------------
    Scene* solar = new Scene("Solar system");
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
}

void Application::createSpheresScene()
{
    // ---------------------------------------------------------------
    // Test scene: four spheres, point light in the middle [0,0,0]
    // around the light: constant, Lambert, Phong, Blinn-Phong
    // ---------------------------------------------------------------
    Scene* spheres = new Scene("Four spheres: constant / Lambert / Phong / Blinn");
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
}

void Application::createClockScene()
{
    Scene* clockScene = new Scene("Clock");
    clockScene->add(models[CLOCK], clockProgram, placeY(0, 0, 0, 0.9f, PI));
    clockScene->add(models[SIGNATURE], basicProgram, place(0.68f, -0.88f, -0.95f, 0.14f));
    scenes.push_back(clockScene);
}

void Application::createNormalsScene()
{
    // ---------------------------------------------------------------
    // 1) Normal conversion: left WRONG (mat3(M) * n), right CORRECT (transpose(inverse(mat3(M))) * n).
    //    Non-uniformly scaled ellipsoids: the wrong normal is not perpendicular to the surface,
    //    so both the diffuse shading and the highlight are wrong.
    // ---------------------------------------------------------------
    Scene* normals = new Scene("Normals: left WRONG, right CORRECT");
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
}

void Application::createFarSideScene()
{
    // ---------------------------------------------------------------
    // 2) Far side of the ball, shininess = 1, light placed BEHIND the balls:
    //    left WRONG (specular term also on the far side), right CORRECT (clipped by diff > 0)
    // ---------------------------------------------------------------
    Scene* backSide = new Scene("Far side: left WRONG (leak), right CORRECT (clipped)");
    backSide->setLight(glm::vec3(0.0f, 0.0f, -3.0f));
    {
        const glm::vec3 eye(0.0f, 0.0f, 7.0f);
        backSide->setCameraStart(eye, -PI / 2.0f, PI / 2.0f, 3.0f);
    }
    backSide->add(models[LIT_SPHERE], phongLeakProgram, place(-1.6f, 0.0f, 0.0f, 1.0f));   // no clipping
    backSide->add(models[LIT_SPHERE], phongClipProgram, place(1.6f, 0.0f, 0.0f, 1.0f));    // clipped
    backSide->add(models[LIGHT_MARKER], constantProgram, place(0.0f, 0.0f, -3.0f, 0.12f));
    scenes.push_back(backSide);
}

void Application::createNightForestScene()
{
    // ---------------------------------------------------------------
    // 3) Night forest with ONE point light (firefly / lantern).
    //    - the light is attenuated: 1 / (kc + kl * d + kq * d^2) -> only its close surroundings are lit,
    //      the intensity keeps falling with the distance
    //    - the rest of the forest stays almost dark (very weak ambient term Ia + distance fog)
    //    - materials: matte ground and bushes (weak specular), trees slightly shinier
    // ---------------------------------------------------------------
    Scene* night = new Scene("Night forest - firefly");
    night->setCameraStart(glm::vec3(0.0f, 1.7f, 14.0f), -PI / 2.0f, PI / 2.0f, 4.0f);
    night->setFreeLook(false);   // cursor stays free, look around with the right mouse button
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
}

void Application::createTexturesScene()
{
    // ---------------------------------------------------------------
    // Textures (T): Shrek, Fiona and the outhouse - several OBJ models, each with its own texture,
    //     wooden ground with a repeated texture (uv > 1, GL_REPEAT) and a skybox (cube map) around the scene.
    // ---------------------------------------------------------------
    Scene* textured = new Scene("Textures - Shrek, Fiona and skybox");
    textured->setFreeLook(false);   // cursor stays free, look around with the right mouse button
    cameraStart(textured, glm::vec3(0.0f, 1.6f, 5.5f), glm::vec3(0.0f, 1.0f, 0.0f), 3.0f);
    textured->setLight(glm::vec3(3.0f, 6.0f, 5.0f));
    textured->setSkybox(skybox);
    textured->add(models[WOOD_PLANE], texturedPhongProgram, makeComposite({ std::make_shared<Scale>(6.0f) }), textures[TEX_WOOD])
        .setKind(ObjectKind::Background).setLabel("floor");
    textured->add(models[SHREK], texturedPhongProgram, placeY(-1.1f, 0.0f, 0.0f, 1.0f, 0.3f), textures[TEX_SHREK]).setLabel("Shrek");
    textured->add(models[FIONA], texturedPhongProgram, placeY(1.0f, 0.0f, 0.2f, 1.0f, -0.3f), textures[TEX_FIONA]).setLabel("Fiona");
    textured->add(models[TOILET], texturedPhongProgram, placeY(0.0f, 0.0f, -2.6f, 0.75f, 0.0f), textures[TEX_TOILET]).setLabel("outhouse");
    // the same model + texture once more, rotating and drawn with the texture-only shader (no lighting)
    textured->add(models[SHREK], texturedProgram, makeComposite({
        std::make_shared<Translate>(glm::vec3(3.4f, 0.0f, -1.5f)),
        std::make_shared<DynamicRotate>(axisY, 0.8f),
        std::make_shared<Scale>(0.6f)
        }), textures[TEX_SHREK]);
    textured->add(models[SIGNATURE], basicProgram, placeY(-3.0f, 0.3f, 1.5f, 0.8f, 0.4f)).setLabel("signature");
    textured->addSpawnable({ "Shrek", models[SHREK], texturedPhongProgram, textures[TEX_SHREK], 1.0f, 0.0f });
    textured->addSpawnable({ "Fiona", models[FIONA], texturedPhongProgram, textures[TEX_FIONA], 1.0f, 0.0f });
    textured->addSpawnable({ "outhouse", models[TOILET], texturedPhongProgram, textures[TEX_TOILET], 0.75f, 0.0f });
    texturesScene = static_cast<int>(scenes.size());
    scenes.push_back(textured);
}

void Application::createGameScene()
{
    // ---------------------------------------------------------------
    // Night forest game (G): catch the fireflies.  Lights of all three types are used at the same time:
    //   - SPOT light:        the flashlight of the player (follows the camera) and the street lamp over the camp
    //   - DIRECTIONAL light: the moon (dim, bluish, parallel rays; the L key switches it)
    //   - POINT lights:      8 fireflies with random motion (each with its own color) and a flickering candle
    // Click on a firefly (the crosshair in the centre) -> it is caught and its light goes out, so the forest
    // gets darker with every catch. Material colors come from the vertex colors (trees) and textures (grass, Shrek).
    // ---------------------------------------------------------------
    Scene* game = new Scene("Night forest - game: catch the fireflies");
    const glm::vec3 gameStart(0.0f, terrain.at(0.0f, 14.0f) + 1.7f, 14.0f);
    game->setCameraStart(gameStart, -PI / 2.0f, PI / 2.0f, 3.0f);
    game->setFreeLook(true);
    game->setCrosshair(true);
    game->setClearColor(glm::vec3(0.008f, 0.012f, 0.032f));         // night sky = fog color
    game->setAmbient(glm::vec3(0.010f, 0.014f, 0.034f));            // Ia: very weak bluish ambient light

    // terrain with the grass texture (lit by the multi-light shader)
    game->add(models[TERRAIN], texturedLightsProgram, nullptr, textures[TEX_GRASS])
        .setKind(ObjectKind::Background).setLabel("terrain");

    // --- camp: street lamp (spot light pointing down), table with a candle (point light), Shrek and Fiona ---
    const glm::vec3 camp(0.0f, 0.0f, 3.0f);
    const float campY = terrain.at(camp.x, camp.z);
    game->add(models[LAMP_POST], lightsTreeProgram, placeY(camp.x, campY, camp.z, 1.0f, 0.0f)).setLabel("lamp");
    game->add(models[LAMP_BULB], constantProgram, makeComposite({
        std::make_shared<Translate>(glm::vec3(camp.x, campY + 2.30f, camp.z)), std::make_shared<Scale>(0.11f) })).setLabel("bulb");

    Light lamp;                                      // street lamp: a cone of warm light on the ground
    lamp.tag = "lamp";
    lamp.type = LightType::Spot;
    lamp.position = glm::vec3(camp.x, campY + 2.28f, camp.z);
    lamp.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    lamp.color = glm::vec3(1.0f, 0.80f, 0.52f) * 4.0f;
    lamp.attenuation = glm::vec3(1.0f, 0.09f, 0.032f);
    lamp.innerAngle = 30.0f;
    lamp.outerAngle = 46.0f;
    game->addLight(lamp);

    const glm::vec3 tablePos(camp.x + 0.2f, 0.0f, camp.z - 1.5f);
    const float tableY = terrain.at(tablePos.x, tablePos.z);
    game->add(models[TABLE], texturedLightsShinyProgram, placeY(tablePos.x, tableY, tablePos.z, 1.0f, PI / 2.0f), textures[TEX_TABLE]).setLabel("table");
    game->add(models[CHAIR], texturedLightsShinyProgram, placeY(tablePos.x + 0.65f, tableY, tablePos.z, 1.0f, -PI / 2.0f), textures[TEX_CHAIR]).setLabel("chair");
    game->add(models[CHAIR], texturedLightsShinyProgram, placeY(tablePos.x - 0.65f, tableY, tablePos.z, 1.0f, PI / 2.0f), textures[TEX_CHAIR]).setLabel("chair");
    game->add(models[SHREK], texturedLightsShinyProgram, placeY(camp.x + 1.5f, terrain.at(camp.x + 1.5f, camp.z + 0.5f), camp.z + 0.5f, 1.0f, 0.5f), textures[TEX_SHREK]).setLabel("Shrek");
    game->add(models[FIONA], texturedLightsShinyProgram, placeY(camp.x - 1.4f, terrain.at(camp.x - 1.4f, camp.z + 0.8f), camp.z + 0.8f, 1.0f, -0.5f), textures[TEX_FIONA]).setLabel("Fiona");

    Light candle;                                    // candle on the table: short range, flickering
    candle.tag = "candle";
    candle.type = LightType::Point;
    candle.position = glm::vec3(tablePos.x, tableY + 0.86f, tablePos.z);
    candle.color = glm::vec3(1.0f, 0.55f, 0.22f) * 2.4f;
    candle.attenuation = glm::vec3(1.0f, 0.7f, 1.8f);
    candle.flicker = 0.22f;
    game->addLight(candle);
    game->add(models[LAMP_BULB], constantProgram, makeComposite({
        std::make_shared<Translate>(candle.position), std::make_shared<Scale>(0.035f) })).setLabel("candle");

    // --- the moon: directional light (all rays are parallel, no position, no attenuation) ---
    Light moon;
    moon.tag = "moon";
    moon.type = LightType::Directional;
    moon.direction = glm::normalize(glm::vec3(0.35f, -0.55f, 0.75f));
    moon.color = glm::vec3(0.20f, 0.27f, 0.50f);
    game->addLight(moon);
    game->add(models[MOON_BALL], constantProgram, makeComposite({
        std::make_shared<Translate>(gameStart - moon.direction * 120.0f), std::make_shared<Scale>(5.0f) }))
        .setKind(ObjectKind::Background).setLabel("moon");

    // --- the flashlight of the player: spot light attached to the camera (position + direction are set every frame) ---
    Light flashlight;
    flashlight.tag = "flashlight";
    flashlight.type = LightType::Spot;
    flashlight.followCamera = true;
    flashlight.color = glm::vec3(1.0f, 0.95f, 0.82f) * 3.2f;
    flashlight.attenuation = glm::vec3(1.0f, 0.07f, 0.017f);
    flashlight.innerAngle = 11.0f;                   // full intensity inside 11 degrees, fades out to 22 degrees
    flashlight.outerAngle = 22.0f;
    flashlight.spotExponent = 20.0f;
    game->addLight(flashlight);

    // --- fireflies: a glowing ball + a point light that moves along the same random path ---
    std::mt19937 gameRng(2024);                      // fixed seed -> the same forest every run
    auto gameRandom = [&gameRng](float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(gameRng); };
    const ModelId fireflyModels[3] = { FIREFLY, FIREFLY_GREEN, FIREFLY_BLUE };
    const glm::vec3 fireflyColors[3] = { glm::vec3(1.0f, 0.85f, 0.35f), glm::vec3(0.55f, 1.0f, 0.35f), glm::vec3(0.45f, 0.80f, 1.0f) };
    firefliesTotal = 8;
    for (int i = 0; i < firefliesTotal; ++i)
    {
        const glm::vec3 base(gameRandom(-11.0f, 11.0f), gameRandom(0.9f, 2.3f), gameRandom(-5.0f, 11.0f));   // x, height, z
        const glm::vec4 freq(gameRandom(0.25f, 0.7f), gameRandom(0.25f, 0.7f), gameRandom(0.4f, 1.1f), gameRandom(0.3f, 0.9f));
        const glm::vec4 phase(gameRandom(0.0f, 2.0f * PI), gameRandom(0.0f, 2.0f * PI), gameRandom(0.0f, 2.0f * PI), gameRandom(0.0f, 2.0f * PI));
        const glm::vec3 amp(gameRandom(1.5f, 3.2f), gameRandom(0.3f, 0.6f), gameRandom(1.5f, 3.2f));
        // random-looking but smooth motion: sums of sines with random frequencies and phases
        const auto path = [=, ground = &terrain](float t) {
            const float x = base.x + amp.x * std::sin(freq.x * t + phase.x) + 0.7f * amp.x * std::sin(2.3f * freq.w * t + phase.w);
            const float z = base.z + amp.z * std::cos(freq.y * t + phase.y) + 0.6f * amp.z * std::sin(1.7f * freq.x * t + phase.z);
            const float y = ground->at(x, z) + base.y + amp.y * std::sin(freq.z * t + phase.z);
            return glm::vec3(x, y, z);
            };
        Light light;
        light.tag = "firefly";
        light.type = LightType::Point;
        light.color = fireflyColors[i % 3] * 1.6f;
        light.attenuation = glm::vec3(1.0f, 0.8f, 2.2f);         // range only ~3 m
        light.path = path;
        const int lightIndex = game->addLight(light);
        game->add(models[fireflyModels[i % 3]], constantProgram, makeComposite({
            std::make_shared<DynamicTranslate>(path), std::make_shared<Scale>(0.15f) }))
            .setKind(ObjectKind::Moving).setLabel("firefly").setLightIndex(lightIndex);
    }

    // --- forest: trees and bushes around (vertex colors, lit by all the lights) ---
    const ModelId gameTrees[] = { NIGHT_CONIFER_DARK, NIGHT_CONIFER_LIGHT, NIGHT_ROUND_MID, NIGHT_ROUND_LIGHT };
    const ModelId gameBushes[] = { NIGHT_BUSH_DARK, NIGHT_BUSH_LIGHT };
    auto gameFreeSpot = [&](float x, float z) {
        return glm::distance(glm::vec2(x, z), glm::vec2(camp.x, camp.z)) > 4.5f
            && glm::distance(glm::vec2(x, z), glm::vec2(gameStart.x, gameStart.z)) > 3.0f;
        };
    for (int i = 0; i < 90; ++i)
    {
        float x, z;
        do { x = gameRandom(-34.0f, 34.0f); z = gameRandom(-34.0f, 34.0f); } while (!gameFreeSpot(x, z));
        game->add(models[gameTrees[gameRng() % 4]], lightsTreeProgram,
            placeY(x, terrain.at(x, z) - 0.05f, z, gameRandom(1.2f, 2.4f), gameRandom(0.0f, 2.0f * PI))).setLabel("tree");
    }
    for (int i = 0; i < 50; ++i)
    {
        float x, z;
        do { x = gameRandom(-34.0f, 34.0f); z = gameRandom(-34.0f, 34.0f); } while (!gameFreeSpot(x, z));
        game->add(models[gameBushes[gameRng() % 2]], lightsMatteProgram,
            placeY(x, terrain.at(x, z) - 0.05f, z, gameRandom(0.7f, 1.6f), gameRandom(0.0f, 2.0f * PI))).setLabel("bush");
    }

    // models that can be inserted (V) or sent along a line (M) in the game scene
    game->addSpawnable({ "Shrek", models[SHREK], texturedLightsShinyProgram, textures[TEX_SHREK], 1.0f, 0.0f });
    game->addSpawnable({ "Fiona", models[FIONA], texturedLightsShinyProgram, textures[TEX_FIONA], 1.0f, 0.0f });
    game->addSpawnable({ "outhouse", models[TOILET], texturedLightsShinyProgram, textures[TEX_TOILET], 0.75f, 0.0f });
    game->addSpawnable({ "conifer", models[NIGHT_CONIFER_LIGHT], lightsTreeProgram, nullptr, 1.5f, 0.0f });
    game->addSpawnable({ "broadleaf", models[NIGHT_ROUND_LIGHT], lightsTreeProgram, nullptr, 1.5f, 0.0f });
    game->addSpawnable({ "bush", models[NIGHT_BUSH_LIGHT], lightsMatteProgram, nullptr, 1.0f, 0.0f });
    gameScene = static_cast<int>(scenes.size());
    scenes.push_back(game);
}

void Application::createClassroomScene()
{
    // ---------------------------------------------------------------
    // Classroom EB408 (U): room + door + whiteboard (with a ZPG topic) + desks and chairs,
    //     extra models: Shrek (teacher), Fiona, globe (Earth) on the teacher's desk, clock with the real time.
    //     The room is 7.6 x 7.3 m, floor y = 0, ceiling ~3.1 m; windows are in the wall x = +3.7 (skybox behind them).
    // ---------------------------------------------------------------
    Scene* classroom = new Scene("Classroom EB408");
    classroom->setFreeLook(false);   // cursor stays free, look around with the right mouse button
    cameraStart(classroom, glm::vec3(3.2f, 1.75f, 7.0f), glm::vec3(-3.9f, 1.5f, 3.8f), 2.0f);
    classroom->setLight(glm::vec3(0.0f, 2.9f, 3.8f));                     // ceiling light in the middle of the room
    classroom->setLightAttenuation(glm::vec3(1.0f, 0.05f, 0.02f));        // weak attenuation
    classroom->setSkybox(skybox);                                          // visible through the windows
    classroom->add(models[EB408_ROOM], texturedPhongProgram, nullptr, textures[TEX_EB408])
        .setKind(ObjectKind::Background).setLabel("classroom EB408");
    // door into the opening in the back wall (x -3.5 .. -2.41, height 2.38 m)
    classroom->add(models[DOOR], texturedPhongProgram, placeY(-2.44f, 0.0f, 7.79f, 1.0f, 0.0f), textures[TEX_DOOR]).setLabel("door");
    // whiteboard on the long wall opposite the windows (the model already faces +X). The wall is slightly skewed
    // (x = -3.91 at the back, -3.75 at the front), so the board is turned by -0.022 rad to lie flat on it.
    classroom->add(models[WHITEBOARD], texturedPhongProgram, placeY(-3.835f, 0.0f, 3.75f, 1.0f, -0.022f), textures[TEX_WHITEBOARD]).setLabel("whiteboard");

    // student desks: 3 rows facing the whiteboard (-X), 3 desks per row, 2 chairs per desk
    const float rowX[] = { -1.2f, 0.5f, 2.2f };
    const float deskZ[] = { 1.45f, 3.35f, 5.25f };
    for (float x : rowX)
    {
        for (float z : deskZ)
        {
            classroom->add(models[TABLE], texturedPhongProgram, placeY(x, 0.0f, z, 1.0f, PI / 2.0f), textures[TEX_TABLE]).setLabel("desk");
            for (float dz : { -0.45f, 0.45f })
                classroom->add(models[CHAIR], texturedPhongProgram, placeY(x + 0.65f, 0.0f, z + dz, 1.0f, -PI / 2.0f), textures[TEX_CHAIR]).setLabel("chair");
        }
    }
    // teacher's desk next to the board + chair facing the students
    classroom->add(models[TABLE], texturedPhongProgram, placeY(-2.75f, 0.0f, 1.4f, 1.0f, PI / 2.0f), textures[TEX_TABLE]).setLabel("teacher desk");
    classroom->add(models[CHAIR], texturedPhongProgram, placeY(-3.4f, 0.0f, 1.4f, 1.0f, PI / 2.0f), textures[TEX_CHAIR]).setLabel("teacher chair");

    // extra models
    classroom->add(models[EARTH], phongProgram, makeComposite({              // rotating globe on the teacher's desk
        std::make_shared<Translate>(glm::vec3(-2.75f, 0.79f, 2.0f)),
        std::make_shared<DynamicRotate>(axisY, 0.6f),
        std::make_shared<Scale>(0.12f)
        })).setLabel("globe");
    classroom->add(models[SHREK], texturedPhongProgram, placeY(-3.0f, 0.0f, 5.6f, 0.85f, PI / 2.0f), textures[TEX_SHREK]).setLabel("Shrek");   // "teacher"
    classroom->add(models[FIONA], texturedPhongProgram, placeY(3.1f, 0.0f, 1.0f, 0.95f, -PI / 2.0f), textures[TEX_FIONA]).setLabel("Fiona");   // by the windows
    classroom->add(models[CLOCK], clockProgram, placeY(1.0f, 2.6f, 7.44f, 0.3f, 0.0f)).setLabel("clock");   // wall clock (real time)

    // models that can be inserted (V) or sent along a line (M) in the classroom
    classroom->addSpawnable({ "Shrek", models[SHREK], texturedPhongProgram, textures[TEX_SHREK], 0.85f, 0.0f });
    classroom->addSpawnable({ "Fiona", models[FIONA], texturedPhongProgram, textures[TEX_FIONA], 0.95f, 0.0f });
    classroom->addSpawnable({ "chair", models[CHAIR], texturedPhongProgram, textures[TEX_CHAIR], 1.0f, 0.0f });
    classroom->addSpawnable({ "desk", models[TABLE], texturedPhongProgram, textures[TEX_TABLE], 1.0f, 0.0f });
    classroom->addSpawnable({ "globe", models[EARTH], phongProgram, nullptr, 0.12f, 0.12f });   // ball: origin in the centre -> lifted by its radius
    classroomScene = static_cast<int>(scenes.size());
    scenes.push_back(classroom);
}
