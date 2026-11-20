#include "raytracer/cylinder.h"
#include "raytracer/quadratic.h"
#include <cmath>

namespace {
constexpr float kRadius = 0.5f;
constexpr float kHalfHeight = 0.5f;
} // namespace

bool Cylinder::intersect(const Ray &ray, Hit &hit) const {
    const glm::vec3 &o = ray.origin;
    const glm::vec3 &d = ray.direction;
    ClosestHit best;

    // Side: x^2 + z^2 - r^2 = 0, limited to |y| <= 0.5
    float a = d.x * d.x + d.z * d.z;
    if (a > 1e-12f) {                       // a ~ 0: ray parallel to the axis, never hits the side
        float b = 2.f * (o.x * d.x + o.z * d.z);
        float c = o.x * o.x + o.z * o.z - kRadius * kRadius;

        float t0, t1;
        if (solveQuadratic(a, b, c, t0, t1)) {
            for (float t : {t0, t1}) {
                glm::vec3 p = o + t * d;
                if (std::abs(p.y) <= kHalfHeight) {
                    best.consider(t, glm::normalize(glm::vec3(p.x, 0.f, p.z)));
                }
            }
        }
    }

    // Caps: planes y = -0.5 and y = +0.5, limited to x^2 + z^2 <= r^2
    if (std::abs(d.y) > 1e-8f) {
        for (float sign : {-1.f, 1.f}) {
            float t = (sign * kHalfHeight - o.y) / d.y;
            glm::vec3 p = o + t * d;
            if (p.x * p.x + p.z * p.z <= kRadius * kRadius + kEpsilon) {
                best.consider(t, glm::vec3(0.f, sign, 0.f));
            }
        }
    }

    if (!best.found) return false;
    hit = best.hit;
    return true;
}

glm::vec2 Cylinder::uv(const glm::vec3 &p, const glm::vec3 &n) const {
    if (n.y > 0.5f)  {
        return glm::vec2(p.x + 0.5f, 0.5f - p.z); // top cap: treat as a plane
    }

    if (n.y < -0.5f) {
        return glm::vec2(p.x + 0.5f, p.z + 0.5f); // bottom cap
    }

    float u = -std::atan2(p.z, p.x) / (2.f * kPi); // how far aroudn the side
    if (u < 0.f) {
        u += 1.f;
    }
    return glm::vec2(u, p.y + 0.5f); // v: height, [-0.5, 0.5] -> [0, 1]
}

void Cylinder::uvGradient(const glm::vec3 &p, const glm::vec3 &n, glm::vec3 &dudp, glm::vec3 &dvdp) const {
    if (n.y > 0.5f) { // top cap: u = x + 0.5, v = 0.5 - z
        dudp = glm::vec3(1.f, 0.f, 0.f);
        dvdp = glm::vec3(0.f, 0.f, -1.f);
    } else if (n.y < -0.5f) { // bottom cap: u = x + 0.5, v = z + 0.5
        dudp = glm::vec3(1.f, 0.f, 0.f);
        dvdp = glm::vec3(0.f, 0.f, 1.f);
    } else { // side: u = angle around y, v = y + 0.5
        dudp = aroundYGradient(p);
        dvdp = glm::vec3(0.f, 1.f, 0.f);
    }
}

glm::vec3 Cylinder::normalChange(const glm::vec3 &p, const glm::vec3 &normal, const glm::vec3 &dp) const {
    if (normal.y != 0.f) {
        return glm::vec3(0.f); // a cap is flat
    }

    glm::vec3 dpSide(dp.x, 0.f, dp.z);
    return (dpSide - normal * glm::dot(normal, dpSide)) / kRadius; // n = (x, 0, z) / r
}