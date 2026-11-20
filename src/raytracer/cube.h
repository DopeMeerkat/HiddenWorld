#pragma once
#include "raytracer/primitive.h"

// axis aligned cube of side len 1 centered at the origin
// each coordinate in [-0.5, 0.5]
class Cube : public Primitive {
public:
    bool intersect(const Ray & ray, Hit &hit) const override;
    glm::vec2 uv(const glm::vec3 &p, const glm::vec3 &normal) const override;
    void uvGradient(const glm::vec3 &p, const glm::vec3 &normal, glm::vec3 &dudp, glm::vec3 &dvdp) const override;
};
