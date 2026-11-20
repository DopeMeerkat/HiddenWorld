#include "raytracer/cube.h"
#include <cmath>

bool Cube::intersect(const Ray &ray, Hit &hit) const {
    const float half = 0.5f;
    bool found = false;

    for (int axis = 0; axis < 3; axis++) { // x = 0, y = 1, z = 2
        if (std::abs(ray.direction[axis]) < 1e-8f) continue;

        for (float sign : {-1.f, 1.f}) { // the face at -0.5 and the face at +0.5
            // Plane equation: origin[axis] + t * direction[axis] = sign * half
            float t = (sign * half - ray.origin[axis]) / ray.direction[axis];
            if (t <= kEpsilon) continue; // behind the ray
            if (found && t >= hit.t) continue; // already have a closer face

            // is the hit point on the actual face of the cube?
            // the other two coordinates inside the square?
            glm::vec3 p = ray.origin + t * ray.direction;
            int a1 = (axis + 1) % 3;
            int a2 = (axis + 2) % 3;
            if (std::abs(p[a1]) > half + kEpsilon || std::abs(p[a2]) > half + kEpsilon) continue;

            found = true;
            hit.t = t;
            hit.normal = glm::vec3(0.f);
            hit.normal[axis] = sign; // outward axis of this face
        }
    }
    return found;
}

glm::vec2 Cube::uv(const glm::vec3 &p, const glm::vec3 &n) const {
    // the face is the one whose outward normal this hit reported (exactly one component is +-1)
    if (n.x > 0.5f) {
        return glm::vec2(0.5f - p.z, p.y + 0.5f); // +x
    }

    if (n.x < -0.5f) {
        return glm::vec2(p.z + 0.5f, p.y + 0.5f); // -x
    }

    if (n.y > 0.5f) {
        return glm::vec2(p.x + 0.5f, 0.5f - p.z); // +y (top)
    }

    if (n.y < - 0.5f) {
        return glm::vec2(p.x + 0.5f, p.z + 0.5f); // -y (bottom)
    }

    if (n.z > 0.5f) {
        return glm::vec2(p.x + 0.5f, p.y + 0.5f); // +z
    }
    return glm::vec2(0.5f - p.x, p.y + 0.5f);
}

void Cube::uvGradient(const glm::vec3 &, const glm::vec3 &n, glm::vec3 &dudp, glm::vec3 &dvdp) const {
    // every face is a plane, so u and v are linear in p: constant gradients, one pair per face
    if (n.x > 0.5f) { // +x: u = 0.5 - z, v = y + 0.5
        dudp = glm::vec3(0.f, 0.f, -1.f);
        dvdp = glm::vec3(0.f, 1.f, 0.f);
    } else if (n.x < -0.5f) { // -x: u = z + 0.5, v = y + 0.5
        dudp = glm::vec3(0.f, 0.f, 1.f);
        dvdp = glm::vec3(0.f, 1.f, 0.f);
    } else if (n.y > 0.5f) { // +y: u = x + 0.5, v = 0.5 - z
        dudp = glm::vec3(1.f, 0.f, 0.f);
        dvdp = glm::vec3(0.f, 0.f, -1.f);
    } else if (n.y < -0.5f) { // -y: u = x + 0.5, v = z + 0.5
        dudp = glm::vec3(1.f, 0.f, 0.f);
        dvdp = glm::vec3(0.f, 0.f, 1.f);
    } else if (n.z > 0.5f) { // +z: u = x + 0.5, v = y + 0.5
        dudp = glm::vec3(1.f, 0.f, 0.f);
        dvdp = glm::vec3(0.f, 1.f, 0.f);
    } else { // -z: u = 0.5 - x, v = y + 0.5
        dudp = glm::vec3(-1.f, 0.f, 0.f);
        dvdp = glm::vec3(0.f, 1.f, 0.f);
    }
}