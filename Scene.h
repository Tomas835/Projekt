/**
 * @file Terrain.h
 *
 * @brief Height of the terrain (teren.obj) - used to put trees, bushes and the camera on the ground
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#pragma once
#include <string>
#include <vector>

// The OBJ terrain is a regular n x n grid of vertices, so the height at (x, z) is a bilinear
// interpolation of the 4 surrounding grid points.
class Terrain
{
public:
    void load(const std::string& objPath);
    float at(float x, float z) const;

private:
    int n = 0;
    float minX = 0.0f, minZ = 0.0f, step = 1.0f;
    std::vector<float> heights;
};
