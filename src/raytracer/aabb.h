#pragma once

#include <cmath>
#include <limits>
#include <glm/glm.hpp>
#include "raytracer/ray.h"
#include <initializer_list>

// Axis-aligned bounding box: the smallest box, with edges parallel to the x/y/z axes,
// that contains something. Stored as its two opposite corners.
struct AABB {

    // Starts empty (min above max) so the first expand() sets both corners.
    glm::vec3 minCorner{std::numeric_limits<float>::max()};
    glm::vec3 maxCorner{std::numeric_limits<float>::lowest()};

    // expands the box so it contains point p
    void expand(const glm::vec3 &p) {
        minCorner = glm::min(minCorner, p);
        maxCorner = glm::max(maxCorner, p);
    }

    // grows the box so it also contains another box.
    void expand(const AABB &other) {
        expand(other.minCorner);
        expand(other.maxCorner);
    }

    glm::vec3 center() const {
        return 0.5f * (minCorner + maxCorner);
    }

    glm::vec3 extent() const {
        return maxCorner - minCorner;
    }

    // Is point p inside (or on the surface of) the box?
    bool contains(const glm::vec3 &p) const {
        return p.x >= minCorner.x && p.x <= maxCorner.x &&
               p.y >= minCorner.y && p.y <= maxCorner.y &&
               p.z >= minCorner.z && p.z <= maxCorner.z;
    }

    // Ray/AABB intersection
    // Returns true if the ray touches the box.
    // tval is the distance t to the nearest point where the ray meets the box (0 if the ray starts inside it).
    bool intersect(const Ray &ray, float &tval) const {
        const float INF = std::numeric_limits<float>::max();
        const float tolerance = 1e-4f;
        tval = INF;

        // a ray that starts inside the box touches it at t = 0.
        // without this, tval would be the distance to the far wall, which is too large to usefor skipping boxes in BVH.
        if (contains(ray.origin)) {
            tval = 0.f;
            return true;
        }

        for (int i = 0; i < 3; i++) { // loop over x, y, z axes
            if (std::abs(ray.direction[i]) < 1e-8f) { // ray is parallel to planes in this direction
                if (ray.origin[i] < minCorner[i] || ray.origin[i] > maxCorner[i]) {
                    return false; // parallel AND outside box: no intersection possible
                }
            } else { // ray not parallel to planes in this direction
                // get t values of ray intersections with both planes
                for (float plane: {minCorner[i], maxCorner[i]}) {
                    float t = (plane - ray.origin[i]) / ray.direction[i];
                    if (t <= 0.f || t >= tval) continue; // behind the ray, or not the smallest so far

                    // is the intersection within the box? check the other two axes
                    glm::vec3 p = ray.origin + t * ray.direction;
                    int a = (i + 1) % 3;
                    int b = (i + 2) % 3;
                    if (p[a] < minCorner[a] - tolerance || p[a] > maxCorner[a] + tolerance ||
                        p[b] < minCorner[b] - tolerance || p[b] > maxCorner[b] + tolerance) continue;

                    tval = t; // update tval: found a valid intersection
                }
            }
        }
        return tval < INF; // true if we found a valid intersection
    }
};