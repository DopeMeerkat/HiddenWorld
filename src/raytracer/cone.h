#pragma once

#include "raytracer/primitive.h"

// Cone along the y axis: height 1, base radius 0.5 at y = -0.5, apex at y = +0.5
class Cone : public Primitive {
public:
    bool intersect(const Ray &ray, Hit &hit) const override;
    glm::vec2 uv(const glm::vec3 &p, const glm::vec3 &normal) const override;
    void uvGradient(const glm::vec3 &p, const glm::vec3 &normal, glm::vec3 &dudp, glm::vec3 &dvdp) const override;
    glm::vec3 normalChange(const glm::vec3 &p, const glm::vec3 &normal, const glm::vec3 &dp) const override;
};
