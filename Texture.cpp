/**
 * @file ObjLoader.cpp
 *
 * @brief Simple Wavefront OBJ loader
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#include "ObjLoader.h"
#include "Model.h"
#include <glm/glm.hpp>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

namespace
{
    struct Corner
    {
        int v = 0;   // OBJ indices are 1-based, 0 = not present
        int t = 0;
        int n = 0;
    };

    // "v", "v/t", "v//n", "v/t/n"
    Corner parseCorner(const std::string& token)
    {
        Corner corner;
        int* fields[3] = { &corner.v, &corner.t, &corner.n };
        size_t start = 0;
        for (int i = 0; i < 3; ++i)
        {
            const size_t slash = token.find('/', start);
            const std::string part = token.substr(start, slash == std::string::npos ? std::string::npos : slash - start);
            if (!part.empty()) *fields[i] = std::atoi(part.c_str());
            if (slash == std::string::npos) break;
            start = slash + 1;
        }
        return corner;
    }

    // OBJ index -> 0-based index into the array (negative index = counted from the end), -1 = invalid
    int resolve(int index, size_t count)
    {
        int result = -1;
        if (index > 0) result = index - 1;
        else if (index < 0) result = static_cast<int>(count) + index;
        return (result >= 0 && result < static_cast<int>(count)) ? result : -1;
    }
}

std::vector<float> ObjLoader::load(const std::string& path)
{
    std::vector<float> result;
    std::ifstream file(path);
    if (!file.is_open())
    {
        std::cerr << "Cannot open the model " << path << std::endl;
        return result;
    }

    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    std::vector<glm::vec2> uvs;
    std::vector<Corner> face;
    std::string line, type, token;

    while (std::getline(file, line))
    {
        if (line.size() < 2 || line[0] == '#') continue;
        std::istringstream in(line);
        type.clear();
        in >> type;

        if (type == "v")
        {
            glm::vec3 p(0.0f);
            in >> p.x >> p.y >> p.z;
            positions.push_back(p);
        }
        else if (type == "vn")
        {
            glm::vec3 n(0.0f);
            in >> n.x >> n.y >> n.z;
            normals.push_back(n);
        }
        else if (type == "vt")
        {
            glm::vec2 t(0.0f);
            in >> t.x >> t.y;
            uvs.push_back(t);
        }
        else if (type == "f")
        {
            face.clear();
            while (in >> token) face.push_back(parseCorner(token));

            // polygon -> triangle fan (0, k, k + 1)
            for (size_t k = 1; k + 1 < face.size(); ++k)
            {
                const Corner tri[3] = { face[0], face[k], face[k + 1] };
                glm::vec3 p[3];
                bool valid = true;
                for (int i = 0; i < 3 && valid; ++i)
                {
                    const int vi = resolve(tri[i].v, positions.size());
                    if (vi < 0) valid = false;
                    else p[i] = positions[vi];
                }
                if (!valid) continue;

                glm::vec3 faceNormal = glm::cross(p[1] - p[0], p[2] - p[0]);
                const float length = glm::length(faceNormal);
                faceNormal = length > 0.0f ? faceNormal / length : glm::vec3(0.0f, 1.0f, 0.0f);

                for (int i = 0; i < 3; ++i)
                {
                    const int ni = resolve(tri[i].n, normals.size());
                    const int ti = resolve(tri[i].t, uvs.size());
                    const glm::vec3 n = ni >= 0 ? normals[ni] : faceNormal;
                    const glm::vec2 t = ti >= 0 ? uvs[ti] : glm::vec2(0.0f);
                    result.insert(result.end(), { p[i].x, p[i].y, p[i].z, n.x, n.y, n.z, t.x, t.y });
                }
            }
        }
        // other records (o, g, s, usemtl, mtllib) are not needed - the texture is set by the application
    }

    std::cout << "Model " << path << ": " << result.size() / 8 << " vertices" << std::endl;
    return result;
}

Model* ObjLoader::loadModel(const std::string& path)
{
    const std::vector<float> data = load(path);
    // 8 floats per vertex: position (0), no color (-1), normal (3), uv (6)
    return new Model(data.data(), static_cast<int>(data.size()), 8, -1, 3, 6);
}
