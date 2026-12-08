#pragma once
#include <glm/glm.hpp>
#include "raytracer/ray.h"

class RayTraceScene;

struct FogParams {
    float density = 0.5f;
    float densityFreq = 1.f;
    float g = 0.5f;
    float sigmaA = 0.5f;
    float sigmaS = 0.5f;
    float radius = 5.f;
    glm::vec3 center{0.f};
};

glm::vec3 marchFog(const RayTraceScene &scene, const FogParams &fog, bool shadows,
                   const Ray &ray, float tEnd, const glm::vec3 &bg);
