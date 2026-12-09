#pragma once

#include <memory>
#include <vector>
#include "raytracer/primitive.h"
#include "raytracer/terrain.h"
#include "utils/scenedata.h"
#include "utils/sceneparser.h"
#include "camera/camera.h"
#include "raytracer/aabb.h"
#include "raytracer/bvh.h"
#include "utils/imagereader.h"
#include "utils/imagefilter.h"
#include "raytracer/environmentmap.h"

// Everything the renderer needs about one object in the scene, computed once at load time, not per ray
struct SceneShape {
    std::unique_ptr<Primitive> primitive;
    glm::mat4 ctm; // obj -> world
    glm::mat4 inverseCtm; // world -> obj
    glm::mat3 normalMatrix; // transpose(inverse(upper-left 3x3 of ctm))
    ScenePrimitive data; // like material (used by lighting in next project)
    AABB worldBounds; // box around the shape in WORLD space, used by the BVH
    std::shared_ptr<Image> texture; // the diffuse texture image or null if this shape has none
    std::shared_ptr<MipPyramid> mipmaps; // all mip levels of the texture, or null if mipmapping is off
    std::shared_ptr<Image> normalMap;
    std::shared_ptr<MipPyramid> normalMipmaps;
};

// Closest hit of a world-space ray
struct SurfaceHit {
    float t;
    glm::vec3 position; // world space
    glm::vec3 normal; // world space, unit len
    const SceneShape *shape;
    glm::vec3 objectPosition; // for UVs - the same hit point, in the shape's object space
    glm::vec3 objectNormal; // the same normal, in object space
};

// A class representing a scene to be ray-traced

// Feel free to make your own design choices for RayTraceScene, the functions below are all optional / for your convenience.
// You can either implement and use these getters, or make your own design.
// If you decide to make your own design, feel free to delete these as TAs won't rely on them to grade your assignments.

class RayTraceScene
{
public:
    RayTraceScene(int width, int height, const RenderData &metaData,
                  bool useAcceleration = false, bool loadTextures = false,
                  bool buildMipmaps = false, bool loadNormalMaps = false,
                  const EnvironmentMapConfig &environmentConfig = {},
                  const CameraOverride &cameraOverride = {},
                  const TerrainParams &terrain = TerrainParams());

    // The getter of the width of the scene
    const int& width() const;

    // The getter of the height of the scene
    const int& height() const;

    // The getter of the global data of the scene
    const SceneGlobalData& getGlobalData() const;

    // The getter of the lights of the scene
    const std::vector<SceneLightData>& getLights() const;

    // The getter of the camera of the scene (returned by const reference)
    const Camera& getCamera() const;

    bool hasEnvironment() const;
    glm::vec3 sampleEnvironmentRadiance(const glm::vec3 &direction) const;
    glm::vec3 sampleEnvironmentIrradiance(const glm::vec3 &normal) const;

    // Finds the closest intersection of a world-space ray with the scene.
    bool intersect(const Ray &ray, SurfaceHit &closest) const;

    // Is anything hit by the ray before distance maxT? For shadow rays, which don't need the closest hit.
    bool occluded(const Ray &ray, float maxT) const;

private:
    // Tests ONE shape against the ray, keeps the result if it is the closest hit so far
    void testShape(const SceneShape &shape, const Ray &ray, bool &found, SurfaceHit &closest) const;

    // Visits the BVH node at nodeIndex and everything below it
    void traverse(int nodeIndex, const Ray &ray, bool &found, SurfaceHit &closest) const;

    int m_width;
    int m_height;
    SceneGlobalData m_globalData;
    std::vector<SceneLightData> m_lights;
    Camera m_camera;
    std::vector<SceneShape> m_shapes;
    bool m_useAcceleration;
    BVH m_bvh;
    std::unique_ptr<EnvironmentMap> m_environment;
};
