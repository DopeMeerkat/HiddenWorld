#define STB_IMAGE_IMPLEMENTATION
#include "../../third_party/stb/stb_image.h"

#include "environmentmap.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 2.f * kPi;

float wrap01(float value) {
    value -= std::floor(value);
    return value;
}

int wrapIndex(int value, int size) {
    value %= size;
    return value < 0 ? value + size : value;
}
}

EnvironmentMap::EnvironmentMap(const EnvironmentMapConfig &config)
    : m_rotationRadians(config.rotationDegrees * kPi / 180.f),
      m_intensity(config.intensity),
      m_irradianceWidth(config.irradianceWidth),
      m_irradianceHeight(config.irradianceHeight) {
    if (m_intensity <= 0.f || !std::isfinite(m_intensity)) {
        m_error = "environment intensity must be finite and positive";
        return;
    }
    if (config.irradianceWidth <= 0 || config.irradianceHeight <= 0) {
        m_error = "irradiance dimensions must be positive";
        return;
    }
    if (!loadHDR(config.filename, m_radiance, m_error)) {
        return;
    }

    const FloatImage integrationSource = resizeEquirectangular(
        m_radiance, std::min(m_radiance.width, 256), std::min(m_radiance.height, 128));
    precomputeIrradiance(integrationSource);
}

EnvironmentMap::EnvironmentMap(FloatImage image, const EnvironmentMapConfig &config)
    : m_radiance(std::move(image)),
      m_rotationRadians(config.rotationDegrees * kPi / 180.f),
      m_intensity(config.intensity),
      m_irradianceWidth(config.irradianceWidth),
      m_irradianceHeight(config.irradianceHeight) {
    if (!m_radiance.valid()) {
        m_error = "invalid floating-point environment image";
        return;
    }
    if (m_intensity <= 0.f || !std::isfinite(m_intensity)) {
        m_error = "environment intensity must be finite and positive";
        return;
    }
    precomputeIrradiance(m_radiance);
}

bool EnvironmentMap::loadHDR(const std::string &filename, FloatImage &image, std::string &error) {
    int width = 0;
    int height = 0;
    int channels = 0;
    float *pixels = stbi_loadf(filename.c_str(), &width, &height, &channels, 3);
    if (!pixels) {
        error = "failed to load HDR environment '" + filename + "': " +
                (stbi_failure_reason() ? stbi_failure_reason() : "unknown error");
        return false;
    }

    image.width = width;
    image.height = height;
    image.pixels.resize(static_cast<std::size_t>(width * height));
    for (int i = 0; i < width * height; ++i) {
        image.pixels[static_cast<std::size_t>(i)] = glm::vec3(
            pixels[3 * i], pixels[3 * i + 1], pixels[3 * i + 2]);
    }
    stbi_image_free(pixels);
    return image.valid();
}

FloatImage EnvironmentMap::resizeEquirectangular(const FloatImage &source, int width, int height) {
    FloatImage result;
    result.width = width;
    result.height = height;
    result.pixels.resize(static_cast<std::size_t>(width * height));
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const glm::vec2 uv((x + 0.5f) / width, (y + 0.5f) / height);
            result.pixels[static_cast<std::size_t>(y * width + x)] = sampleBilinear(source, uv);
        }
    }
    return result;
}

glm::vec2 EnvironmentMap::directionToUV(const glm::vec3 &direction, float rotationRadians) {
    const glm::vec3 d = glm::normalize(direction);
    const float theta = std::acos(std::clamp(d.y, -1.f, 1.f));
    const float phi = std::atan2(d.z, d.x) - rotationRadians;
    return glm::vec2(wrap01(phi / kTwoPi + 0.5f), theta / kPi);
}

glm::vec3 EnvironmentMap::uvToDirection(const glm::vec2 &uv) {
    const float theta = uv.y * kPi;
    const float phi = (uv.x - 0.5f) * kTwoPi;
    const float sinTheta = std::sin(theta);
    return glm::vec3(sinTheta * std::cos(phi), std::cos(theta), sinTheta * std::sin(phi));
}

glm::vec3 EnvironmentMap::sampleBilinear(const FloatImage &image, const glm::vec2 &uv) {
    if (!image.valid()) return glm::vec3(0.f);

    const float x = wrap01(uv.x) * image.width - 0.5f;
    const float y = std::clamp(uv.y, 0.f, 1.f) * image.height - 0.5f;
    const int x0 = static_cast<int>(std::floor(x));
    const int y0 = static_cast<int>(std::floor(y));
    const float tx = x - x0;
    const float ty = y - y0;
    const int yA = std::clamp(y0, 0, image.height - 1);
    const int yB = std::clamp(y0 + 1, 0, image.height - 1);

    const glm::vec3 a = glm::mix(image.at(wrapIndex(x0, image.width), yA),
                                  image.at(wrapIndex(x0 + 1, image.width), yA), tx);
    const glm::vec3 b = glm::mix(image.at(wrapIndex(x0, image.width), yB),
                                  image.at(wrapIndex(x0 + 1, image.width), yB), tx);
    return glm::mix(a, b, ty);
}

void EnvironmentMap::precomputeIrradiance(const FloatImage &source) {
    if (!source.valid()) {
        m_error = "invalid irradiance source image";
        return;
    }

    m_irradiance.width = m_irradianceWidth;
    m_irradiance.height = m_irradianceHeight;
    m_irradiance.pixels.assign(
        static_cast<std::size_t>(m_irradianceWidth * m_irradianceHeight), glm::vec3(0.f));

    const float dPhi = kTwoPi / source.width;
    const float dTheta = kPi / source.height;
    for (int y = 0; y < m_irradianceHeight; ++y) {
        for (int x = 0; x < m_irradianceWidth; ++x) {
            const glm::vec2 normalUV(
                (x + 0.5f) / m_irradianceWidth,
                (y + 0.5f) / m_irradianceHeight);
            const glm::vec3 normal = uvToDirection(normalUV);
            glm::vec3 irradiance(0.f);
            for (int sourceY = 0; sourceY < source.height; ++sourceY) {
                const float theta = kPi * (sourceY + 0.5f) / source.height;
                const float sinTheta = std::sin(theta);
                const float solidAngle = dPhi * dTheta * sinTheta;
                for (int sourceX = 0; sourceX < source.width; ++sourceX) {
                    const glm::vec2 sourceUV(
                        (sourceX + 0.5f) / source.width,
                        (sourceY + 0.5f) / source.height);
                    const glm::vec3 direction = uvToDirection(sourceUV);
                    const float cosine = std::max(0.f, glm::dot(normal, direction));
                    irradiance += source.at(sourceX, sourceY) * cosine * solidAngle;
                }
            }
            m_irradiance.at(x, y) = irradiance;
        }
    }
}

bool EnvironmentMap::valid() const {
    return m_error.empty() && m_radiance.valid() && m_irradiance.valid();
}

const std::string &EnvironmentMap::error() const {
    return m_error;
}

glm::vec3 EnvironmentMap::sampleRadiance(const glm::vec3 &direction) const {
    return m_intensity * sampleBilinear(m_radiance, directionToUV(direction, m_rotationRadians));
}

glm::vec3 EnvironmentMap::sampleIrradiance(const glm::vec3 &normal) const {
    return m_intensity * sampleBilinear(m_irradiance, directionToUV(normal, m_rotationRadians));
}
