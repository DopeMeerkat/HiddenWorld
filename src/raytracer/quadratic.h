#pragma once

#include <cmath>
#include <utility>

// Solves a*t^2 + b*t + c = 0 for real t. On success returns true with t0 <= t1.

inline bool solveQuadratic(float a, float b, float c, float &t0, float &t1) {
    float discriminant = b * b - 4.f * a * c;
    if (discriminant < 0.f) return false;

    float root = std::sqrt(discriminant);
    t0 = (-b - root) / (2.f * a);
    t1 = (-b + root) / (2.f * a);
    if (t0 > t1) std::swap(t0, t1); // (The swap matters: for the cone, a can be negative, which flips the order.)
    return true;
}