#pragma once

#include <string>
#include <vector>

#include <glm/glm.hpp>

struct FloatImage {
    int width = 0;
    int height = 0;
    std::vector<glm::vec3> pixels;

    bool valid() const {
        return width > 0 && height > 0 &&
               pixels.size() == static_cast<std::size_t>(width * height);
    }

    glm::vec3 &at(int x, int y) {
        return pixels[static_cast<std::size_t>(y * width + x)];
    }

    const glm::vec3 &at(int x, int y) const {
        return pixels[static_cast<std::size_t>(y * width + x)];
    }
};

struct EnvironmentMapConfig {
    std::string filename;
    float rotationDegrees = 0.f;
    float intensity = 1.f;
    int irradianceWidth = 32;
    int irradianceHeight = 16;
};

class EnvironmentMap {
public:
    explicit EnvironmentMap(const EnvironmentMapConfig &config);
    EnvironmentMap(FloatImage image, const EnvironmentMapConfig &config);

    bool valid() const;
    const std::string &error() const;

    glm::vec3 sampleRadiance(const glm::vec3 &direction) const;
    glm::vec3 sampleIrradiance(const glm::vec3 &normal) const;

    void precomputeIrradiance(const FloatImage &source);

private:
    static bool loadHDR(const std::string &filename, FloatImage &image, std::string &error);
    static FloatImage resizeEquirectangular(const FloatImage &source, int width, int height);
    static glm::vec2 directionToUV(const glm::vec3 &direction, float rotationRadians);
    static glm::vec3 uvToDirection(const glm::vec2 &uv);
    static glm::vec3 sampleBilinear(const FloatImage &image, const glm::vec2 &uv);

    FloatImage m_radiance;
    FloatImage m_irradiance;
    int m_irradianceWidth = 32;
    int m_irradianceHeight = 16;
    float m_rotationRadians = 0.f;
    float m_intensity = 1.f;
    std::string m_error;
};
