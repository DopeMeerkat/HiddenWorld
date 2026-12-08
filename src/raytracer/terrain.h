#pragma once
#include "raytracer/primitive.h"
#include "terrain/terraingenerator.h"

struct TerrainParams {
    int octaves = 7;
    float frequency = 2.f;
    float amplitude = 0.35f;
    int seed = 1230;
    int steps = 200;
    float eps = 1e-4f;
};

class Terrain : public Primitive {
public:
    void setParams(const TerrainParams &params);

    bool intersect(const Ray &ray, Hit &hit) const override;
    glm::vec2 uv(const glm::vec3 &p, const glm::vec3 &normal) const override;
    // below not used as terrain is non-reflective/refractive
    void uvGradient(const glm::vec3 &p, const glm::vec3 &normal, glm::vec3 &dudp, glm::vec3 &dvdp) const override;
    SceneMaterial shadeMaterial(const SceneMaterial &m, const glm::vec3 &worldNormal) const override;

private:
    float height(float x, float z) const { return m_gen.getHeight(x + 0.5f, z + 0.5f); } // offset to [-0.5, 0.5] instead of [0, 1]

    TerrainGenerator m_gen;
    int m_steps = 200;
    float m_eps = 1e-4f;
    glm::vec4 m_rock{0.35f, 0.3f, 0.25f, 1.f};
    glm::vec4 m_grass{0.3f, 0.5f, 0.2f, 1.f};
};
