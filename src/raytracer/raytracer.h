#pragma once

#include <glm/glm.hpp>
#include <random>
#include "utils/ini_utils.h"
#include "utils/rgba.h"
#include "raytracer/ray.h"
#include <cstdint>
#include "raytracer/fog.h"
#include "raytracer/terrain.h"

#define RAY_TRACE_MAX_DEPTH 4
#define RAY_TRACE_DEFAULT_SPP 64

// A forward declaration for the RaytraceScene class

class RayTraceScene;

// How big one sample is on the screen, carried along with the ray
struct Footprint {
    glm::vec3 dOdx = glm::vec3(0.f), dOdy = glm::vec3(0.f); // change of the ray's origin per sample step (0 for the camera ray)
    glm::vec3 dDdx, dDdy; // camera ray: change of the direction per sample step (right, down)
    glm::vec3 dpdx, dpdy; // world space: movement of the hit point per sample step
};

// A class representing a ray-tracer
class RayTracer
{
public:
    struct Config {
        bool enableShadow        = false;
        bool enableReflection    = false;
        bool enableRefraction    = false;
        bool enableTextureMap    = false;
        TextureFilterType textureFilterType = TextureFilterType::Nearest;
        bool enableParallelism   = false;
        bool enableSuperSample   = false;
        bool enableAcceleration  = false;
        bool enableDepthOfField  = false;
        int maxRecursiveDepth    = RAY_TRACE_MAX_DEPTH;
        int samplesPerPixel      = RAY_TRACE_DEFAULT_SPP;
        SuperSamplerPattern superSamplerPattern = SuperSamplerPattern::Grid;
        bool onlyRenderNormals   = false;
        bool enableMipMapping    = false;
        bool mipDebugColors      = false;
        bool enableRayDifferentials = false;
        bool enableNormalMapping = false;
        bool enableAmbientOcclusion = false;
        bool enableReflectionAO = false;
        int aoSamplesPerSide = 4;
        float time = 0.f; // animation time for scrolling textures (one frame = one value)
        bool enableEnvironmentBackground = false;
        bool enableEnvironmentDiffuse = false;
        bool enableToneMapping = false;
        float exposure = 1.f;
        bool arForeground = false;
        bool enableVolume        = false;
        FogParams fog;
        TerrainParams terrain;
    };

public:
    RayTracer(Config config);

    // Renders the scene synchronously.
    // The ray-tracer will render the scene and fill imageData in-place.
    // @param imageData The pointer to the imageData to be filled.
    // @param scene The scene to be rendered.
    void render(RGBA *imageData, const RayTraceScene &scene, std::uint8_t *mask = nullptr);


private:
    const Config m_config;

    // Renders the rows [rowBegin, rowEnd) of the image.
    void renderRows(RGBA *imageData, const RayTraceScene &scene, int rowBegin, int rowEnd,
                    std::uint8_t *mask) const;

    // the color seen along a ray, recursive for reflections
    // depth = number of reflection bounces so far (0 for the camera's own ray).
    glm::vec3 traceRay(const RayTraceScene &scene, const Ray &ray, int depth, Footprint footprint, std::mt19937 &rng) const;
};
