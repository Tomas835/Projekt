/**
 * @file ModelFactory.h
 *
 * @brief Functions that build the models (VBO + VAO) from the vertex arrays
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#pragma once
#include "Model.h"
#include "ProceduralModels.h"
#include <glm/glm.hpp>
#include <vector>

namespace ModelFactory
{
    Model* makeModel(std::vector<float> data);        // position + color (6 floats per vertex)
    Model* createSquareModel();                       // exercise 2: square, the 4th vertex is yellow
    Model* createTriangleModel();
    Model* createClockModel();                        // clock.h + dial, one draw call
    Model* createLitSphere(const glm::vec3& color);   // sphere.h with a color (position, color, normal)
    Model* createSignatureModel();                    // login vyl0034
    Model* createTexturedPlane(float tiles);          // plane with uv coordinates (position, normal, uv)
    Model* createBoxModel(const glm::vec3& color);    // unit cube (sleepers, rails of the track)
    Model* createGrassModel();                        // tuft of grass (instancing)
    Model* createLocomotiveModel();                   // train for the Bezier spline, front = +Z
    Model* createWagonModel(const glm::vec3& color);

    // Procedural model generated with normals (position, color, normal) and pure material colors
    template <class Builder>
    Model* makeLitModel(Builder build)
    {
        proc::litMode() = true;                  // addTri() emits 9 floats per vertex while this is on
        const proc::Data data = build();
        proc::litMode() = false;
        return new Model(data.data(), static_cast<int>(data.size()), 9, 3, 6);
    }

}
