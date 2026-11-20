#pragma once

#include "raytracer/primitive.h"

// Cylinder along the y axis: radius 0.5, height 1, centered at the origin
class Cylinder : public Primitive {
public:
    bool intersect(const Ray &ray, Hit &hit) const override;
    glm::vec2 uv(const glm::vec3 &p, const glm::vec3 &normal) const override;
    void uvGradient(const glm::vec3 &p, const glm::vec3 &normal, glm::vec3 &dudp, glm::vec3 &dvdp) const override;
    glm::vec3 normalChange(const glm::vec3 &p, const glm::vec3 &normal, const glm::vec3 &dp) const override;
};
