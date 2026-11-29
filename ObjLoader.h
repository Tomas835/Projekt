/**
 * @file ResourceIds.h
 *
 * @brief Indexes of the models and textures in Application::models / Application::textures
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#pragma once

constexpr float PI = 3.14159265358979323846f;

// The order must match the order of models.push_back() / textures.push_back() in Application::createModels()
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
    TERRAIN,
    FIREFLY_GREEN, FIREFLY_BLUE, MOON_BALL, LAMP_BULB, LAMP_POST,
    SQUARE,
    // Bezier scene: every instanced object needs its own model (its VAO holds the instance buffer)
    INST_CONIFER_DARK, INST_CONIFER_LIGHT, INST_ROUND_MID, INST_ROUND_LIGHT, INST_GRASS,
    INST_SLEEPER, INST_RAIL, INST_HANDLE_LINE, INST_CURVE_DOT,
    LOCOMOTIVE, WAGON_BLUE, WAGON_GREEN, GRASS_PLANE
};

enum TextureId
{
    TEX_SHREK, TEX_FIONA, TEX_TOILET, TEX_WOOD,
    TEX_EB408, TEX_DOOR, TEX_WHITEBOARD, TEX_CHAIR, TEX_TABLE,
    TEX_GRASS
};
