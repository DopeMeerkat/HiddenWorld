#include "raytracer/cone.h"
#include "raytracer/quadratic.h"
#include <cmath>

namespace {
constexpr float kRadius = 0.5f;
constexpr float kHalfHeight = 0.5f;
// Side surface: x^2 + z^2 - (1/4)(y - 0.5)^2 = 0, limited to -0.5 <= y <= 0.5.
// Offers the candidate t if its hit point lies on the real cone (not the mirror cone above the apex).
void considerSide(const Ray &ray, float t, ClosestHit &best) {
    glm::vec3 p = ray.origin + t * ray.direction;
    if (std::abs(p.y) > kHalfHeight) return;

    glm::vec3 n(2.f * p.x, 0.5f * (0.5f - p.y), 2.f * p.z);   // gradient of f
    if (glm::length(n) < 1e-8f) {
        n = glm::vec3(0.f, 1.f, 0.f);                          // at the apex the gradient is zero
    }
    best.consider(t, glm::normalize(n));
}
} // namespace

bool Cone::intersect(const Ray &ray, Hit &hit) const {
    const glm::vec3 &o = ray.origin;
    const glm::vec3 &d = ray.direction;
    ClosestHit best;

    // Side: plug the ray into f and collect powers of t
    float a = d.x * d.x + d.z * d.z - 0.25f * d.y * d.y;
    float b = 2.f * (o.x * d.x + o.z * d.z) - 0.5f * (o.y - 0.5f) * d.y;
    float c = o.x * o.x + o.z * o.z - 0.25f * (o.y - 0.5f) * (o.y - 0.5f);

    if (std::abs(a) > 1e-8f) {
        float t0, t1;
        if (solveQuadratic(a,b,c, t0, t1)) {
            considerSide(ray, t0, best);
            considerSide(ray, t1, best);
        }
    } else if (std::abs(b) > 1e-8f) {  // ray parallel to the cone's side: linear equation
        considerSide(ray, -c / b, best);
    }

    // Base cap: plane y = -0.5, limited to x^2 + z^2 <= r^2
    if (std::abs(d.y) > 1e-8f) {
        float t = (-kHalfHeight - o.y) / d.y;
        glm::vec3 p = o + t * d;
        if (p.x * p.x + p.z * p.z <= kRadius * kRadius + kEpsilon) {
            best.consider(t, glm::vec3(0.f, -1.f, 0.f));
        }
    }
    if (!best.found) return false;
    hit = best.hit;
    return true;
}

glm::vec2 Cone::uv(const glm::vec3 &p, const glm::vec3 &n) const {
    if (n.y < -0.5f) {
        return glm::vec2(p.x + 0.5f, p.z + 0.5f); // base cap as the cone has no top cap
    }
    float u = -std::atan2(p.z, p.x) / (2.f * kPi);
    if (u < 0.f) {
        u += 1.f;
    }
    return glm::vec2(u, p.y + 0.5f);
}

void Cone::uvGradient(const glm::vec3 &p, const glm::vec3 &n, glm::vec3 &dudp, glm::vec3 &dvdp) const {
    if (n.y < -0.5f) { // base cap: u = x + 0.5, v = z + 0.5
        dudp = glm::vec3(1.f, 0.f, 0.f);
        dvdp = glm::vec3(0.f, 0.f, 1.f);
    } else { // side: u = angle around y, v = y + 0.5
        dudp = aroundYGradient(p);
        dvdp = glm::vec3(0.f, 1.f, 0.f);
    }
}

glm::vec3 Cone::normalChange(const glm::vec3 &p, const glm::vec3 &normal, const glm::vec3 &dp) const {
    if (normal.y < 0.f) {
        return glm::vec3(0.f); // the cap is flat
    }

    glm::vec3 gradient(2.f * p.x, 0.5f * (0.5f - p.y), 2.f * p.z); // gradient of f, normal = gradient / |gradient|
    glm::vec3 hessianDp(2.f * dp.x, -0.5f * dp.y, 2.f * dp.z); // (second derivatives of f) * dp
    return (hessianDp - normal * glm::dot(normal, hessianDp)) / std::max(glm::length(gradient), 1e-4f);
}