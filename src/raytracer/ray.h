#pragma once

#include <glm/glm.hpp>

// A ray P(t) = origin + t * direction, for t >= 0. Direction NOT required to be unit len.
struct Ray {
    glm::vec3 origin;
    glm::vec3 direction;
};