#include "raytracer/sphere.h"
#include "raytracer/quadratic.h"
#include <cmath>
#include <algorithm>

bool Sphere::intersect(const Ray &ray, Hit &hit) const {
    const float radius = 0.5f;

    // Plug P + tD into f(x,y,z) = x^2 + y^2 + z^2 - r^2 = 0  ->  a t^2 + b t + c = 0
    float a = glm::dot(ray.direction, ray.direction); // D·D
    float b = 2.f * glm::dot(ray.origin, ray.direction); // 2(O·D)
    float c = glm::dot(ray.origin, ray.origin) - radius * radius; // O·O − r²

    float t0, t1;
    if (!solveQuadratic(a, b, c, t0, t1)) return false; // complex roots: ray misses

    // Smallest t in front of the ray. If t0 is behind us (camera inside the sphere), use t1.
    float t = (t0 > kEpsilon) ? t0 : t1;
    if (t <= kEpsilon) return false; // sphere entirely behind the ray

    hit.t = t;
    hit.normal = glm::normalize(ray.origin + t * ray.direction); // gradient (2x,2y,2z) normalized
    return true;
}

glm::vec2 Sphere::uv(const glm::vec3 &p, const glm::vec3 &) const {
    const float radius = 0.5f;
    float latitude = std::asin(std::clamp(p.y / radius, -1.f, 1.f)); // phi in [-pi/2, pi/2];
    float v = latitude / kPi + 0.5f;

    float u = 0.5f; // at the poles u is undefined, us 0.5
    if (std::abs(p.x) > 1e-6f || std::abs(p.z) > 1e-6f) {
        u = -std::atan2(p.z, p.x) / (2.f * kPi); // fraction of the way around teh equator
        if (u < 0.f) {
            u += 1.f;
        }
    }
    return glm::vec2(u, v);
}

void Sphere::uvGradient(const glm::vec3 &p, const glm::vec3 &, glm::vec3 &dudp, glm::vec3 &dvdp) const {
    const float radius = 0.5f;
    dudp = aroundYGradient(p);
    float h2 = std::max(radius * radius - p.y * p.y, 1e-8f); // 0 at the poles, where v is steepest
    dvdp = glm::vec3(0.f, 1.f / (kPi * std::sqrt(h2)), 0.f);
}

glm::vec3 Sphere::normalChange(const glm::vec3 &p, const glm::vec3 &normal, const glm::vec3 &dp) const {
    return (dp - normal * glm::dot(normal, dp)) / glm::length(p); // n = p / |p|
}