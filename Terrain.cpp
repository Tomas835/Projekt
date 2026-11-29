/**
 * @file Terrain.cpp
 *
 * @brief Height of the terrain (teren.obj) - used to put trees, bushes and the camera on the ground
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#include "Terrain.h"
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

void Terrain::load(const std::string& objPath)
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

float Terrain::at(float x, float z) const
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
