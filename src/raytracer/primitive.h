#pragma once

#include <algorithm>
#include <cmath>
#include <memory>
#include <glm/glm.hpp>
#include "raytracer/ray.h"
#include "utils/scenedata.h"

// smallest t we accept as a hit
// avoids false hits at t ~= 0 from rounding error.
constexpr float kEpsilon = 1e-4f;
constexpr float kPi = 3.14159265358979f;

// Where does this ray hit this single shape?
// Result of intersecting a ray with one primitive, in OBJECT space.
struct Hit {
    float t; // how far along the ray the hit is (P + t * D)
    glm::vec3 normal; // which way the surface faces at that point, unit len 1
};

// Keeps the closest valid candidate among the surfaces of one primitive.
struct ClosestHit {
    bool found = false;
    Hit hit{};

    // Offer a candidate. It is kept only if it is in front of the ray and closer than the best so far.
    void consider(float t, const glm::vec3 &normal) {
        if (t <= kEpsilon || (found && t >= hit.t)) return;
        found = true;
        hit.t = t;
        hit.normal = normal;
    }
};

// Gradient of u = -atan2(z, x) / (2pi), the angle around the y axis used by the sphere, cylinder, and cone
inline glm::vec3 aroundYGradient(const glm::vec3 &p) {
    float r2 = std::max(p.x * p.x + p.z * p.z, 1e-8f); // keeps the axis (where u is undefined) from dividing by 0
    return glm::vec3(p.z, 0.f, -p.x) / (2.f * kPi * r2);
}

// A shape definted in its own object space (centered at the origin, fits in a unit box)
class Primitive {
public:
    virtual ~Primitive() = default;

    // ray is in obj space. On a hit, fills hit with the smallest t > kEpsilon and returns true
    virtual bool intersect(const Ray &ray, Hit &hit) const = 0;

    // (u, v) in [0, 1]^2 of a point on this shape's surface
    // p and normal are in obj space, the normal being the one intersect() reported there
    virtual glm::vec2 uv(const glm::vec3 &p, const glm::vec3 &normal) const = 0;

    // Gradients of u, v w.r.t the obj space point p (same p and normal as uv())
    virtual void uvGradient(const glm::vec3 &p, const glm::vec3 &normal, glm::vec3 &dudp, glm::vec3 &dvdp) const = 0;

    // How the unit normal changes when the obj space point p moves by dp along the surface. Flat shapes: 0
    virtual glm::vec3 normalChange(const glm::vec3 &p, const glm::vec3 &normal, const glm::vec3 &dp) const {
        return glm::vec3(0.f);
    }

    virtual SceneMaterial shadeMaterial(const SceneMaterial &m, const glm::vec3 &worldNormal) const {
        return m;
    }

    // Returns the primitive for a scene-file type, or nullptr if not supported yet
    static std::unique_ptr<Primitive> create(PrimitiveType type);
};
