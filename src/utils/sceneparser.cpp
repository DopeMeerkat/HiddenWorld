#include "sceneparser.h"
#include "scenefilereader.h"
#include <glm/gtx/transform.hpp>


namespace {

// Depth-first walk of the scene graph. ctm is passed BY VALUE so each child
// gets its own copy and siblings never see each other's transformations.
void traverse(const SceneNode *node, glm::mat4 ctm, RenderData &renderData) {
    // 1. Fold this node's transformations into the CTM, in list order
    for (const SceneTransformation *t : node->transformations) {
        switch (t->type) {
        case TransformationType::TRANSFORMATION_TRANSLATE:
            ctm = ctm * glm::translate(t->translate);
            break;
        case TransformationType::TRANSFORMATION_SCALE:
            ctm = ctm * glm::scale(t->scale);
            break;
        case TransformationType::TRANSFORMATION_ROTATE:
            ctm = ctm * glm::rotate(t->angle, t->rotate);
            break;
        case TransformationType::TRANSFORMATION_MATRIX: // scenes that gies a raw 4x4 matrix directly
            ctm = ctm * t->matrix;
            break;
        }
    }

    // 2. Store each primitive together with its final CTM
    for (const ScenePrimitive *prim : node->primitives) {
        renderData.shapes.push_back(RenderShapeData{*prim, ctm});
    }

    // 3. Lights: position is a point (w = 1), direction is a vector (w = 0)
    for (const SceneLight *light : node->lights) {
        SceneLightData data{};
        data.id = light->id;
        data.type = light->type;
        data.color = light->color;
        data.function = light->function;
        data.penumbra = light->penumbra;
        data.angle = light->angle;
        data.width = light->width;
        data.height = light->height;
        data.pos = ctm * glm::vec4(0.f, 0.f, 0.f, 1.f);
        data.dir = ctm * light->dir; // a direction: w = 0 (stored in the light)
        renderData.lights.push_back(data);
    }

    // 4. Recurse into children, passing the current ctm down
    // the children then multiply their own transformations on the right
    for (const SceneNode *child : node->children) {
        traverse(child, ctm, renderData);
    }
}

} // namespace

bool SceneParser::parse(std::string filepath, RenderData &renderData) {
    ScenefileReader fileReader = ScenefileReader(filepath);
    bool success = fileReader.readJSON();
    if (!success) {
        return false;
    }

    renderData.globalData = fileReader.getGlobalData();
    renderData.cameraData = fileReader.getCameraData();

    renderData.shapes.clear();
    renderData.lights.clear();
    traverse(fileReader.getRootNode(), glm::mat4(1.f), renderData);

    return true;
}
