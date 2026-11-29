/**
 * @file ObjLoader.h
 *
 * @brief Simple Wavefront OBJ loader
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#pragma once
#include <string>
#include <vector>

class Model;

// Simple loader of the Wavefront OBJ format (without external libraries).
// Supports the records v, vt, vn and f (triangles and polygons - polygons are split into a triangle fan),
// face corners in the forms v, v/t, v//n, v/t/n and negative (relative) indices.
// If the file has no normals, a face normal is computed; if it has no uv, (0, 0) is used.
namespace ObjLoader
{
    // Returns interleaved triangle vertices: position (3), normal (3), uv (2) = 8 floats per vertex
    std::vector<float> load(const std::string& path);

    // Creates a Model with attributes position (location 0), normal (location 2), uv (location 3)
    Model* loadModel(const std::string& path);
}
