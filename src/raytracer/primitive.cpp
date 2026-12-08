#include "raytracer/primitive.h"
#include "raytracer/sphere.h"
#include "raytracer/cube.h"
#include "raytracer/cylinder.h"
#include "raytracer/cone.h"
#include "raytracer/terrain.h"

std::unique_ptr<Primitive> Primitive::create(PrimitiveType type) {
    switch(type) {
    case PrimitiveType::PRIMITIVE_SPHERE:
        return std::make_unique<Sphere>();
    case PrimitiveType::PRIMITIVE_CUBE:
        return std::make_unique<Cube>();
    case PrimitiveType::PRIMITIVE_CYLINDER:
        return std::make_unique<Cylinder>();
    case PrimitiveType::PRIMITIVE_CONE:
        return std::make_unique<Cone>();
    case PrimitiveType::PRIMITIVE_TERRAIN:
        return std::make_unique<Terrain>();
    default:
        return nullptr; // unsupported type (e.g. meshes)
    }
}