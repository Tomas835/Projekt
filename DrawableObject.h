/**
 * @file DrawableObject.h
 *
 * @brief Drawable object = model + shader program + transformation (+ texture, id for picking)
 *
 * @author Tomas Vyletal (vyl0034)
 * @note Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
 **/
#pragma once
#include "Model.h"
#include "ShaderProgram.h"
#include "Texture.h"
#include "Transform.h"
#include <string>

// What the object is - decides what a click on it does (see Application::handlePick).
enum class ObjectKind
{
    Scenery,      // ordinary object of the scene (tree, chair, ...): can be selected and deleted
    Background,   // ground / room: can be identified (and used for unProject), but not highlighted or deleted
    Placed,       // model inserted by the user (V mode)
    Moving,       // model moving along a line A -> B (M mode): a click on it deletes it
    Marker,       // small ball marking the first point A while the second point is being chosen
    ControlPoint  // control point of a Bezier curve: can be selected and moved (arrows), not deleted
};

class DrawableObject
{
public:
    // texture is optional (nullptr = object without a texture); it is borrowed from the Application,
    // so one texture can be shared by several objects (e.g. all chairs in the classroom)
    DrawableObject(Model* model, ShaderProgram* program, TransformPtr transform = nullptr, Texture* texture = nullptr);

    void setTransform(TransformPtr newTransform);
    void setTexture(Texture* newTexture);
    glm::mat4 modelMatrix(float time) const;
    void draw(float time) const;

    // Highlight of the selected object: the same model scaled by "grow", drawn with the given (constant color)
    // program only where the stencil buffer does NOT contain this object's id -> an outline around the object.
    void drawOutline(ShaderProgram* outlineProgram, float time, float grow) const;

    // Unique id of the object in its scene (0 = no id). The id is written into the stencil buffer in draw().
    // The stencil buffer has 8 bits, so only ids 1..255 can be picked; Scene::add() takes care of that.
    unsigned int getId() const { return id; }
    void setId(unsigned int newId) { id = newId; }

    ObjectKind getKind() const { return kind; }
    DrawableObject& setKind(ObjectKind newKind) { kind = newKind; return *this; }

    // index of the light of the scene that belongs to this object (firefly) or -1; catching the object turns the light off
    int getLightIndex() const { return lightIndex; }
    DrawableObject& setLightIndex(int index) { lightIndex = index; return *this; }

    const std::string& getLabel() const { return label; }
    DrawableObject& setLabel(const std::string& newLabel) { label = newLabel; return *this; }

private:
    Model* model;
    ShaderProgram* program;
    TransformPtr transform;
    Texture* texture;

    unsigned int id;
    ObjectKind kind;
    int lightIndex = -1;
    std::string label;
};
