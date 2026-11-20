#pragma once
#include "raytracer/primitive.h"

// Sphere of radius 0.5 centered at the origin
// x^2 + y^2 + z^2 - 0.25 = 0
class Sphere: public Primitive {
public:
    bool intersect(const Ray &ray, Hit &hit) const override;
    glm::vec2 uv(const glm::vec3 &p, const glm::vec3 &normal) const override;
    void uvGradient(const glm::vec3 &p, const glm::vec3 &normal, glm::vec3 &dudp, glm::vec3 &dvdp) const override;
    glm::vec3 normalChange(const glm::vec3 &p, const glm::vec3 &normal, const glm::vec3 &dp) const override;
};
