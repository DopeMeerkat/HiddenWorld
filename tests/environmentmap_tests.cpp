#include "raytracer/environmentmap.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace {
bool closeEnough(const glm::vec3 &a, const glm::vec3 &b, float tolerance) {
    return glm::length(a - b) <= tolerance;
}

void require(bool condition, const char *message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}
}

int main() {
    EnvironmentMapConfig constantConfig;
    constantConfig.filename = "tests/assets/constant.hdr";
    constantConfig.irradianceWidth = 32;
    constantConfig.irradianceHeight = 16;
    EnvironmentMap constant(constantConfig);
    require(constant.valid(), constant.error().c_str());

    require(closeEnough(constant.sampleRadiance(glm::vec3(1, 0, 0)), glm::vec3(2.f, 1.f, 0.5f), 0.05f),
            "raw HDR radiance was not preserved");
    const glm::vec3 expected = glm::vec3(2.f, 1.f, 0.5f) * 3.14159265f;
    require(closeEnough(constant.sampleIrradiance(glm::vec3(1, 0, 0)), expected, 0.08f),
            "constant environment does not produce pi times radiance");
    require(closeEnough(constant.sampleIrradiance(glm::vec3(0, 1, 0)), expected, 0.08f),
            "constant environment varies with normal");

    EnvironmentMapConfig directionalConfig;
    directionalConfig.filename = "tests/assets/directional.hdr";
    directionalConfig.irradianceWidth = 32;
    directionalConfig.irradianceHeight = 16;
    EnvironmentMap directional(directionalConfig);
    require(directional.valid(), directional.error().c_str());
    const float facing = directional.sampleIrradiance(glm::vec3(1, 0, 0)).r;
    const float opposite = directional.sampleIrradiance(glm::vec3(-1, 0, 0)).r;
    require(facing > opposite * 1.5f, "directional environment does not follow the bright lobe");

    EnvironmentMapConfig rotatedConfig = directionalConfig;
    rotatedConfig.rotationDegrees = 180.f;
    EnvironmentMap rotated(rotatedConfig);
    require(rotated.valid(), rotated.error().c_str());
    const float rotatedFacing = rotated.sampleIrradiance(glm::vec3(1, 0, 0)).r;
    require(rotatedFacing < facing, "environment rotation does not change irradiance direction");

    std::cout << "environment map tests passed\n";
    return EXIT_SUCCESS;
}
