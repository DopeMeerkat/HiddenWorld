#include "raytracer.h"
#include "raytracescene.h"
#include "utils/mippalette.h"

#include <algorithm>
#include <functional>
#include <thread>
#include <vector>
#include <cmath>
#include <limits>
#include <random>

namespace {

constexpr float kShadowEpsilon = 1e-3f; // how far to push a shadow ray off the surface
constexpr float kReflectEpsilon = 1e-3f; // how far to push a reflected ray off the surface
constexpr float kRefractEpsilon = 1e-3f; // how far to push a refracted ray past the surface
constexpr float kAoEpsilon = 1e-3f;
constexpr float kAoRadius = 1.f;
constexpr float kPi = 3.14159265358979323846f;

//not using glm::reflect
// mirror of an incident direction about a unit normal
glm::vec3 reflectDir(const glm::vec3 &incident, const glm::vec3 &n) {
    return incident - 2.f * glm::dot(incident, n) * n;
}


// Direction of a ray after crossing a surface, by Snell's law and glm::refract is not used
// d: unit incoming direction. n: unit normal facing AGAINST the ray (n·d < 0)
// eta = n1 / n2: the index of the medium the ray is leaving over the one it is entering
// Returns false on total internal reflection, where no transmitted ray exists
bool refractDir(const glm::vec3 &d, const glm::vec3 &n, float eta, glm::vec3 &out) {
    float cosI = -glm::dot(d, n);
    float k = 1.f - eta * eta * (1.f - cosI * cosI); // cos^2 of the transmitted angle
    if (k < 0.f) {
        return false;
    }
    out = eta * d + (eta * cosI - std::sqrt(k)) * n;
    return true;
}

// float color in [0, 1] -> 8 bit, clamping (tone mapping)
glm::vec3 toneMapAndEncode(glm::vec3 c, const RayTracer::Config &config) {
    if (config.enableToneMapping) {
        c *= config.exposure;
        c = c / (glm::vec3(1.f) + c);
    }
    c = glm::clamp(c, 0.f, 1.f);
    // The existing renderer treats material and light values as display-linear;
    // preserve that convention unless HDR tone mapping is explicitly enabled.
    return c;
}

RGBA toRGBA(const glm::vec3 &c) {
    glm::vec3 clamped = glm::clamp(c, 0.f, 1.f);
    return RGBA{static_cast<std::uint8_t>(255 * clamped.r),
                static_cast<std::uint8_t>(255 * clamped.g),
                static_cast<std::uint8_t>(255 * clamped.b)};
}

// The surface normal, flipped if needed so it faces the viewer
// toCamera must be a unit vector
glm::vec3 facingNormal(const SurfaceHit &hit, const glm::vec3 &toCamera) {
    return (glm::dot(hit.normal, toCamera) < 0.f) ? -hit.normal : hit.normal;
}

// One texel of an image as a color in [0, 1]. Wraps around so the texture tiles.
glm::vec3 fetchTexel(const Image &image, int x, int y) {
    x = ((x % image.width) + image.width) % image.width; // + width keeps negative results positive
    y = ((y % image.height) + image.height) % image.height;
    const RGBA &texel = image.data[y * image.width + x];
    return glm::vec3(texel.r, texel.g, texel.b) / 255.f; // 8 bit to [0, 1]
}

// glm::mix is not allowed
// do linear interpolation a + t * (b - a)
glm::vec3 lerpColor(const glm::vec3 &a, const glm::vec3 &b, float t) {
    return (1.f - t) * a + t * b;
}

// u, v are the already tiled texture coordinates
glm::vec3 sampleNearest(const Image &image, float u, float v) {
    int x = static_cast<int>(std::floor(u * image.width));
    int y = static_cast<int>(std::floor((1.f - v) * image.height)); // uv's origin is bottom-left, an image's is top-left: flip v by 1 - v
    return fetchTexel(image, x, y);
}

// do lerp 3 times
// Texel i is centered at i + 0.5 in image coordinates, in lecture 11, it says that each pixel owns a unit inverval around it
// so subtract 0.5 to get index coordinates before floor. Same convention for every mip level
glm::vec3 sampleBilinear(const Image &image, float u, float v) {
    float x = u * image.width - 0.5f;
    float y = (1.f - v) * image.height - 0.5f;

    int x1 = static_cast<int>(std::floor(x)); // top-left of the 4 surrounding texels
    int y1 = static_cast<int>(std::floor(y));
    float tx = x - x1; // fractional parts are the blend weights
    float ty = y - y1;

    glm::vec3 top = lerpColor(fetchTexel(image, x1, y1), fetchTexel(image, x1 + 1, y1), tx);
    glm::vec3 bottom = lerpColor(fetchTexel(image, x1, y1 + 1), fetchTexel(image, x1 + 1, y1 + 1), tx);
    return lerpColor(top, bottom, ty);
}

glm::vec3 sampleTexture(const Image &image, const SceneFileMap &map, const glm::vec2 &uv, TextureFilterType filter) {
    // tile the texture repeatU x repeatV times across the surface
    float u = uv.x * map.repeatU;
    float v = uv.y * map.repeatV;

    switch (filter) {
    case TextureFilterType::Nearest:
        return sampleNearest(image, u, v);
    case TextureFilterType::Bilinear:
    case TextureFilterType::Trilinear: // trilinear = bilinear on each of the two mip levels
    default:
        return sampleBilinear(image, u, v);
    }
}

// // P3 - Nearest-neighbor color of an image texture at (u, v)
// glm::vec3 sampleTexture(const Image &image, const SceneFileMap &map, const glm::vec2 &uv) {
//     // tile the texture repeatU x repeatV times across the surface
//     float u = uv.x * map.repeatU;
//     float v = uv.y * map.repeatV;

//     int x = static_cast<int>(std::floor(u * image.width));
//     int y = static_cast<int>(std::floor((1.f - v) * image.height)); // uv's origin is bottom-left, an image's is top-left: flip v

//     x = ((x % image.width) + image.width) % image.width; // wrap into the image; + width keeps negative results positive
//     y = ((y % image.height) + image.height) % image.height;

//     const RGBA &texel = image.data[y * image.width + x];
//     return glm::vec3(texel.r, texel.g, texel.b) / 255.f; // 8-bit -> [0, 1]
// }

// Which mip level (as a float) fits the number of texels one sample covers
float mipLevel(const SurfaceHit &hit, const Footprint &footprint, const SceneFileMap &map, const Image &base, int maxLevel) {
    glm::vec3 dudp, dvdp; // object space
    hit.shape->primitive->uvGradient(hit.objectPosition, hit.objectNormal, dudp, dvdp);

    // the hit point's movement in object space (a direction, so w = 0)
    glm::vec3 dpdxObject = glm::vec3(hit.shape->inverseCtm * glm::vec4(footprint.dpdx, 0.f));
    glm::vec3 dpdyObject = glm::vec3(hit.shape->inverseCtm * glm::vec4(footprint.dpdy, 0.f));

    // s = u * repeatU * W, t = v * repeatV * H
    float dsdx = glm::dot(dudp, dpdxObject) * map.repeatU * base.width;
    float dtdx = glm::dot(dvdp, dpdxObject) * map.repeatV * base.height;
    float dsdy = glm::dot(dudp, dpdyObject) * map.repeatU * base.width;
    float dtdy = glm::dot(dvdp, dpdyObject) * map.repeatV * base.height;

    float X = std::sqrt(dsdx * dsdx + dtdx * dtdx); // side lengths of the quad in texels
    float Y = std::sqrt(dsdy * dsdy + dtdy * dtdy);
    float S = std::max(X, Y);

    if (!std::isfinite(S)) {
        return static_cast<float>(maxLevel);
    }
    if (S <= 1.f) {
        return 0.f; // less than one texel per sample: use the full resolution texture
    }
    return std::min(std::log2(S), static_cast<float>(maxLevel));
}

// Color of one mip level at uv: the palette color when debugging, else the filtered texture
glm::vec3 mipTexel(const MipPyramid &mipmaps, int level, const SceneFileMap &map, const glm::vec2 &uv, const RayTracer::Config &config) {
    if (config.mipDebugColors) {
        QColor c = mipPalette[level];
        return glm::vec3(c.red(), c.green(), c.blue()) / 255.f;
    }
    return sampleTexture(*mipmaps[level], map, uv, config.textureFilterType); // same texel-center convention as sampleBilinear
}

glm::vec3 rgbToNorm(const glm::vec3 &rgb) {
    glm::vec3 normal = 2.f * rgb - glm::vec3(1.f);
    float length = glm::length(normal);
    return length > 1e-8f ? normal / length : glm::vec3(0.f, 0.f, 1.f);
}

glm::mat3 tbn(const SurfaceHit &hit, const glm::vec3 &worldNormal) {
    glm::vec3 dudp, dvdp;
    hit.shape->primitive->uvGradient(hit.objectPosition, hit.objectNormal, dudp, dvdp);

    glm::vec3 objectNormal = glm::normalize(hit.objectNormal);
    glm::vec3 tangent = dudp - glm::dot(dudp, objectNormal) * objectNormal;
    if (glm::dot(tangent, tangent) < 1e-12f) {
        glm::vec3 axis = std::abs(objectNormal.y) < 0.9f ? glm::vec3(0.f, 1.f, 0.f) : glm::vec3(1.f, 0.f, 0.f);
        tangent = glm::cross(axis, objectNormal);
    }
    tangent = glm::normalize(tangent);

    glm::vec3 bitangent = dvdp - glm::dot(dvdp, objectNormal) * objectNormal;
    bitangent -= glm::dot(bitangent, tangent) * tangent;
    if (glm::dot(bitangent, bitangent) < 1e-12f) {
        bitangent = glm::cross(objectNormal, tangent);
    }
    bitangent = glm::normalize(bitangent);

    glm::mat3 ctm = glm::mat3(hit.shape->ctm);
    glm::vec3 worldTangent = ctm * tangent;
    worldTangent -= glm::dot(worldTangent, worldNormal) * worldNormal;
    worldTangent = glm::normalize(worldTangent);

    glm::vec3 worldBitangent = ctm * bitangent;
    worldBitangent -= glm::dot(worldBitangent, worldNormal) * worldNormal;
    worldBitangent -= glm::dot(worldBitangent, worldTangent) * worldTangent;
    if (glm::dot(worldBitangent, worldBitangent) < 1e-12f) {
        worldBitangent = glm::cross(worldNormal, worldTangent);
    }
    worldBitangent = glm::normalize(worldBitangent);
    if (glm::dot(glm::cross(worldTangent, worldBitangent), worldNormal) < 0.f) {
        worldBitangent = -worldBitangent;
    }

    return glm::mat3(worldTangent, worldBitangent, worldNormal);
}

glm::vec3 normalMapping(const SurfaceHit &hit, const Footprint &footprint, const RayTracer::Config &config) {
    const SceneMaterial &material = hit.shape->data.material;
    if (!material.bumpMap.isUsed || !hit.shape->normalMap) {
        return hit.normal;
    }

    glm::vec2 uv = hit.shape->primitive->uv(hit.objectPosition, hit.objectNormal);
    glm::vec3 normColor;
    if (config.enableMipMapping && hit.shape->normalMipmaps) {
        const MipPyramid &mipmaps = *hit.shape->normalMipmaps;
        int maxLevel = static_cast<int>(mipmaps.size()) - 1;
        float level = mipLevel(hit, footprint, material.bumpMap, *mipmaps[0], maxLevel);
        if (config.textureFilterType == TextureFilterType::Trilinear) {
            int lower = static_cast<int>(std::floor(level));
            int upper = std::min(lower + 1, maxLevel);
            float alpha = level - lower;
            normColor = lerpColor(sampleTexture(*mipmaps[lower], material.bumpMap, uv, config.textureFilterType),
                                  sampleTexture(*mipmaps[upper], material.bumpMap, uv, config.textureFilterType), alpha);
        } else {
            int mip = static_cast<int>(std::ceil(level));
            normColor = sampleTexture(*mipmaps[mip], material.bumpMap, uv, config.textureFilterType);
        }
    } else {
        normColor = sampleTexture(*hit.shape->normalMap, material.bumpMap, uv, config.textureFilterType);
    }

    glm::vec3 worldNormal = tbn(hit, hit.normal) * rgbToNorm(normColor);
    return glm::normalize(worldNormal);
}

glm::vec2 stratifiedSample(int sampleIndex, int samplesPerSide, std::mt19937 &rng) {
    int row = sampleIndex / samplesPerSide;
    int column = sampleIndex % samplesPerSide;
    std::uniform_real_distribution<float> unit(0.f, 1.f);
    return glm::vec2((column + unit(rng)) / samplesPerSide,
                     (row + unit(rng)) / samplesPerSide);
}

glm::vec3 hemisphereSample(const glm::vec2 &sample) {
    float radius = std::sqrt(sample.x);
    float theta = 2.f * kPi * sample.y;
    return glm::vec3(radius * std::cos(theta),
                     radius * std::sin(theta),
                     std::sqrt(1.f - sample.x));
}

float ambientOcclusion(const RayTraceScene &scene,
                       const SurfaceHit &hit,
                       const glm::vec3 &toCamera,
                       int aoSamplesPerSide,
                       std::mt19937 &rng) {
    int samplesPerSide = std::max(1, aoSamplesPerSide);
    int sampleCount = samplesPerSide * samplesPerSide;
    int visibleSamples = 0;
    glm::vec3 normal = facingNormal(hit, toCamera);
    glm::mat3 worldTbn = tbn(hit, normal);
    glm::vec3 origin = hit.position + kAoEpsilon * normal;

    for (int sampleIndex = 0; sampleIndex < sampleCount; sampleIndex++) {
        glm::vec2 sample = stratifiedSample(sampleIndex, samplesPerSide, rng);
        glm::vec3 aoDir = glm::normalize(worldTbn * hemisphereSample(sample));
        Ray aoRay{origin, aoDir};
        if (!scene.occluded(aoRay, kAoRadius)) {
            visibleSamples++;
        }
    }

    return static_cast<float>(visibleSamples) / sampleCount;
}

//Phong lighting at one hit point
glm::vec3 phong(const RayTraceScene &scene, const SurfaceHit &hit, const glm::vec3 &toCamera, const Footprint &footprint, float accessibility, const RayTracer::Config &config) { // toCamera is a unit vector
    const SceneGlobalData &g = scene.getGlobalData();
    const SceneMaterial m = hit.shape->primitive->shadeMaterial(hit.shape->data.material, hit.normal);

    glm::vec3 N = config.enableNormalMapping ? normalMapping(hit, footprint, config) : hit.normal;
    if (glm::dot(N, toCamera) < 0.f) {
        N = -N;
    }

    glm::vec3 color = accessibility * g.ka * glm::vec3(m.cAmbient); // ambient


    // The diffuse color is the same for every light, so compute it once, then a texture can replace it
    glm::vec3 diffuseColor = g.kd * glm::vec3(m.cDiffuse);
    if (config.enableTextureMap && hit.shape->texture) {
        glm::vec2 uv = hit.shape->primitive->uv(hit.objectPosition, hit.objectNormal);
        // scrolling texture: slide the lookup along the surface as time passes.
        // The texture wraps (fetchTexel uses modulo), so it loops forever.
        uv += glm::vec2(m.textureMap.scrollU, m.textureMap.scrollV) * config.time;

        glm::vec3 texel;
        if (config.enableMipMapping && hit.shape->mipmaps) {
            const MipPyramid &mipmaps = *hit.shape->mipmaps;
            int maxLevel = static_cast<int>(mipmaps.size()) - 1;
            float level = mipLevel(hit, footprint, m.textureMap, *mipmaps[0], maxLevel);
            if (config.textureFilterType == TextureFilterType::Trilinear) {
                int lower = static_cast<int>(std::floor(level));
                int upper = std::min(lower + 1, maxLevel); // at the last level there is nothing above
                float alpha = level - lower; // fractional part = weight of the upper level
                texel = lerpColor(mipTexel(mipmaps, lower, m.textureMap, uv, config),
                                  mipTexel(mipmaps, upper, m.textureMap, uv, config), alpha);
            } else {
                texel = mipTexel(mipmaps, static_cast<int>(std::ceil(level)), m.textureMap, uv, config); // one level only
            }
        } else {
            texel = sampleTexture(*hit.shape->texture, m.textureMap, uv, config.textureFilterType);
        }

        diffuseColor = (1.f - m.blend) * diffuseColor + m.blend * texel; // linear interpolation no mix func
    }

    if (config.enableEnvironmentDiffuse && scene.hasEnvironment()) {
        color += diffuseColor * scene.sampleEnvironmentIrradiance(N) / kPi;
    }

    for (const SceneLightData &light : scene.getLights()) {
        glm::vec3 L;
        float attenuation = 1.f; // directional light, no attenuation
        float lightDist = std::numeric_limits<float>::infinity(); // directional light is infinitely far away
        switch(light.type) {
        case LightType::LIGHT_DIRECTIONAL:
            L = glm::normalize(-glm::vec3(light.dir)); // towards the light
            break;
        case LightType::LIGHT_POINT:
        case LightType::LIGHT_SPOT: { // a spot light is a point light + a cone
            glm::vec3 toLight = glm::vec3(light.pos) - hit.position; // from the surface point to the light
            float d = glm::length(toLight); // distance
            L = toLight/d; // unit direction to the light
            float denom = light.function.x + light.function.y * d + light.function.z * d * d; // c1 + c2*d + c3*d^2
            attenuation = std::min(1.f, 1.f / denom);
            lightDist = d; // blockers farther than this are behind the light
            if (light.type == LightType::LIGHT_SPOT) {
                glm::vec3 spotDir = glm::normalize(glm::vec3(light.dir)); // the axis of the cone
                float cosX = std::clamp(glm::dot(-L, spotDir), -1.f, 1.f); // -L points from the light to the surface
                float x = std::acos(cosX);
                float outer = light.angle;
                float inner = light.angle - light.penumbra;
                if (x > outer) {
                    continue; // outside the cone, so no light
                }
                if (x > inner) { // in the penumbra, so smooth fall off
                    float t = (x - inner) / light.penumbra;
                    float falloff = -2.f * t * t * t + 3.f * t * t;
                    attenuation *= 1.f - falloff;
                }
            }
            break;
        }
        default:
            continue; // unknown light type: skip it
        }

        float nDotL = glm::dot(N, L);
        if (nDotL <= 0.f) {
            continue; // light is behind the surface, no diffuse or specular
        }

        if (config.enableShadow) {
            Ray shadowRay{hit.position + kShadowEpsilon * L, L}; // start slightly off the surface
            if (scene.occluded(shadowRay, lightDist - kShadowEpsilon)) {
                continue; // light is blocked so ignore its contribution
            }
        }

        // diffuse
        color += attenuation * diffuseColor * glm::vec3(light.color) * nDotL;

        // specular
        glm::vec3 R = reflectDir(-L, N);
        float rDotV = std::max(0.f, glm::dot(R, toCamera));
        float spec = (m.shininess > 0.f) ? std::pow(rDotV, m.shininess) : 1.f; // pow(0, 0) edge case
        color += attenuation * g.ks * glm::vec3(m.cSpecular) * glm::vec3(light.color) * spec;
    }
    return color;
}

// ---
// Ray differentials

// How the facing normal N changes when the hit point moves by dp (world space)
glm::vec3 normalChangeWorld(const SurfaceHit &hit, const glm::vec3 &N, const glm::vec3 &dp) {
    // in object space, then through the normal matrix, then differentiate normalize()
    glm::vec3 dpObject = glm::vec3(hit.shape->inverseCtm * glm::vec4(dp, 0.f)); // a displacement, so w = 0
    glm::vec3 dnObject = hit.shape->primitive->normalChange(hit.objectPosition, hit.objectNormal, dpObject);
    glm::vec3 m = hit.shape->normalMatrix * hit.objectNormal; // world normal before normalizing
    glm::vec3 dm = hit.shape->normalMatrix * dnObject;
    glm::vec3 dN = (dm - hit.normal * glm::dot(hit.normal, dm)) / glm::length(m);

    if (glm::dot(hit.normal, N) < 0.f) {
        dN = -dN; // N is hit.normal flipped to face the viewer
    }

    return dN;
}

// How the reflected direction changes when the ray moves one sample step (Igehy 1999, eq. 14-15):
// dR = dD - 2 [ (D.N) dN + d(D.N) N ]
// D: unit incident direction, len: length of the ray's stored direction, dD: change of the stored direction, dp: movement of the hit point
glm::vec3 reflectedDirectionChange(const SurfaceHit &hit, const glm::vec3 &N, const glm::vec3 &D, float len, const glm::vec3 &dD, const glm::vec3 &dp) {
    glm::vec3 dDunit = (dD - D * glm::dot(D, dD)) / len; // the stored direction is not a unit vector: differentiate D / |D|
    glm::vec3 dN = normalChangeWorld(hit, N, dp);
    float dDotN = glm::dot(dDunit, N) + glm::dot(D, dN); // d(D.N)
    return dDunit - 2.f * (glm::dot(D, N) * dN + dDotN * N);
}

// Same for the refracted direction T (Igehy 1999, eq. 16-19): T = eta D - mu N, mu = eta (D.N) - (T.N)
// N must face against the ray (D.N < 0), the same N that refractDir used
glm::vec3 refractedDirectionChange(const SurfaceHit &hit, const glm::vec3 &N, const glm::vec3 &D, const glm::vec3 &T, float eta, float len, const glm::vec3 &dD, const glm::vec3 &dp) {
    glm::vec3 dDunit = (dD - D * glm::dot(D, dD)) / len;
    glm::vec3 dN = normalChangeWorld(hit, N, dp);
    float dDotN = glm::dot(dDunit, N) + glm::dot(D, dN); // d(D.N)

    float mu = eta * glm::dot(D, N) - glm::dot(T, N);
    float dMu = (eta - eta * eta * glm::dot(D, N) / glm::dot(T, N)) * dDotN;
    return eta * dDunit - (mu * dN + dMu * N);
}

// ---

// Halton sequence: write index in the given base and mirror its digits around the decimal point
float radicalInverse(int index, int base) {
    float result = 0.f;
    float f = 1.f / base;
    while (index > 0) {
        result += f * (index % base);
        index /= base;
        f /= base;
    }
    return result;
}

// where inside a pixel one sample goes, as an offset in [0, 1)^2 (pixel units)
// (sx, sy) is the sample's cell in a side x side grid over the pixel.
glm::vec2 samplePosition(SuperSamplerPattern pattern, int sx, int sy, int side, std::mt19937 &rng) {
    std::uniform_real_distribution<float> unit(0.f, 1.f); // uniform in [0, 1)

    switch(pattern) {
    case SuperSamplerPattern::Random:
        return glm::vec2(unit(rng), unit(rng)); // anywhere in the pixel
    case SuperSamplerPattern::Stratified:
        return glm::vec2((sx + unit(rng)) / side, (sy + unit(rng)) / side); // random inside cell (sx, sy)
    case SuperSamplerPattern::Halton: {
        int k = sy * side + sx + 1; // sample number in this pixel; skip 0, which gives the point (0, 0)
        return glm::vec2(radicalInverse(k, 2), radicalInverse(k, 3));
    }
    case SuperSamplerPattern::Grid:
    default:
        return glm::vec2((sx + 0.5f) / side, (sy + 0.5f) / side); // center of cell (sx, sy)
    }
}

} // namespace

RayTracer::RayTracer(Config config) :
    m_config(config)
{}

void RayTracer::render(RGBA *imageData, const RayTraceScene &scene, std::uint8_t *mask) {
    const int height = scene.height();

    if (!m_config.enableParallelism) {
        renderRows(imageData, scene, 0, height, mask); // single-threaded
        return;
    }

    // Level 2 parallelism: one band of rows per hardware thread.
    const int threadCount = static_cast<int>(std::max(1u, std::thread::hardware_concurrency()));
    const int rowsPerThread = (height + threadCount - 1) / threadCount; // divide, rounding up

    std::vector<std::thread> threads;
    for (int t = 0; t < threadCount; ++t) {
        int rowBegin = t * rowsPerThread;
        int rowEnd = std::min(height, rowBegin + rowsPerThread);
        if (rowBegin >= rowEnd) break; // fewer rows than threads

        threads.emplace_back(&RayTracer::renderRows, this, imageData, std::cref(scene), rowBegin, rowEnd, mask);
    }

    for (std::thread &thread : threads) {
        thread.join(); // wait until every band is finished
    }
}

// Recursive ray tracing: the color seen along ray
// depth counts the reflection bounces so far (0 = the camera's own ray)
glm::vec3 RayTracer::traceRay(const RayTraceScene &scene, const Ray &ray, int depth, Footprint footprint, std::mt19937 &rng) const {
    SurfaceHit hit;
    if (!scene.intersect(ray, hit)) {
        const glm::vec3 background = m_config.enableEnvironmentBackground && scene.hasEnvironment()
            ? scene.sampleEnvironmentRadiance(ray.direction)
            : glm::vec3(0.f);
        if (m_config.enableVolume) {
            return marchFog(scene, m_config.fog, m_config.enableShadow, ray, INFINITY, background);
        }
        return background;
    }
    if (m_config.onlyRenderNormals) {
        return hit.normal * 0.5f + 0.5f; // normal as color: [-1, 1] -> [0, 1]
    }

    if (depth == 0 || m_config.enableRayDifferentials) { // dp/dx = q - (n.q)/(n.d)d, where q = dO/dx + t(dD/dx)
        float nd = glm::dot(hit.normal, ray.direction);
        glm::vec3 qx = footprint.dOdx + hit.t * footprint.dDdx;
        glm::vec3 qy = footprint.dOdy + hit.t * footprint.dDdy;
        footprint.dpdx = qx - glm::dot(hit.normal, qx) / nd * ray.direction;
        footprint.dpdy = qy - glm::dot(hit.normal, qy) / nd * ray.direction;
    }

    glm::vec3 toCamera = -glm::normalize(ray.direction); // unit vector back toward where the ray came from
    float accessibility = 1.f;
    if (m_config.enableAmbientOcclusion && (depth == 0 || m_config.enableReflectionAO)) {
        accessibility = ambientOcclusion(scene, hit, toCamera, m_config.aoSamplesPerSide, rng);
    }
    glm::vec3 color = phong(scene, hit, toCamera, footprint, accessibility, m_config); // ambient + lights + shadows + texture

    const SceneMaterial &m = hit.shape->data.material;
    bool reflective = glm::length(glm::vec3(m.cReflective)) > 0.f; // nonzero reflective color?
    if (m_config.enableReflection && reflective && depth < m_config.maxRecursiveDepth) {
        glm::vec3 N = facingNormal(hit, toCamera);
        glm::vec3 R = reflectDir(-toCamera, N); // mirror direction of the incoming ray
        Ray reflected{hit.position + kReflectEpsilon * R, R}; // start slightly off the surface
        Footprint reflectedFootprint = footprint; // without ray differentials the eye ray's footprint is reused
        if (m_config.enableRayDifferentials) {
            glm::vec3 D = -toCamera; // unit incident direction
            float len = glm::length(ray.direction);
            reflectedFootprint.dOdx = footprint.dpdx; // the reflected ray starts at the hit point
            reflectedFootprint.dOdy = footprint.dpdy;
            reflectedFootprint.dDdx = reflectedDirectionChange(hit, N, D, len, footprint.dDdx, footprint.dpdx);
            reflectedFootprint.dDdy = reflectedDirectionChange(hit, N, D, len, footprint.dDdy, footprint.dpdy);
        }
        // reflection is weighted by k_s and cReflective and is NOT distance-attenuated
        color += scene.getGlobalData().ks * glm::vec3(m.cReflective) * traceRay(scene, reflected, depth + 1, reflectedFootprint, rng);
    }

    bool transparent = glm::length(glm::vec3(m.cTransparent)) > 0.f; // nonzero transparent color?
    if (m_config.enableRefraction && transparent && depth < m_config.maxRecursiveDepth) {
        glm::vec3 d = glm::normalize(ray.direction);
        glm::vec3 N = hit.normal; //outward normal
        float ior = (m.ior > 0.f) ? m.ior : 1.f; // a missing index means no bending
        float eta; // n1/n2: index of the medium we leave over the one we enter

        glm::vec3 transmitWeight; // how much of the refracted ray's color we keep
        if (glm::dot(d, N) < 0.f) {
            eta = 1.f / ior; // entering the object from air
            transmitWeight = scene.getGlobalData().kt * glm::vec3(m.cTransparent); // the object's tint, applied once on entry
        } else {
            eta = ior; // leaving the object into air
            N = -N; // make the normal face against the incoming ray
            transmitWeight = glm::vec3(1.f); // leaving: the tint was already applied when the ray went in
        }

        glm::vec3 T;
        if (refractDir(d, N, eta, T)) { // false = total internal reflection, so nothing is transmitted
            Ray refracted{hit.position + kRefractEpsilon * T, T}; // start just inside the new medium
            Footprint refractedFootprint = footprint; // without ray differentials the eye ray's footprint is reused
            if (m_config.enableRayDifferentials) {
                float len = glm::length(ray.direction);
                refractedFootprint.dOdx = footprint.dpdx; // the refracted ray starts at the hit point
                refractedFootprint.dOdy = footprint.dpdy;
                refractedFootprint.dDdx = refractedDirectionChange(hit, N, d, T, eta, len, footprint.dDdx, footprint.dpdx);
                refractedFootprint.dDdy = refractedDirectionChange(hit, N, d, T, eta, len, footprint.dDdy, footprint.dpdy);
            }
            // like reflection, transmission is weighted by k_t and cTransparent and is not distance-attenuated, the weight applies once, on entry
            color += transmitWeight * traceRay(scene, refracted, depth + 1, refractedFootprint, rng);
        }
    }

    if (m_config.enableVolume) {
        color = marchFog(scene, m_config.fog, m_config.enableShadow, ray, hit.t, color);
    }

    return color;
}

// Renders the rows [rowBegin, rowEnd) of the image.
// Each call writes only to its own rows and only reads the scene, so threads
// working on different bands never touch the same memory.
void RayTracer::renderRows(RGBA *imageData, const RayTraceScene &scene, int rowBegin, int rowEnd,
                           std::uint8_t *mask) const {
    const Camera &camera = scene.getCamera();
    const int width = scene.width();
    const int height = scene.height();

    // Sampeles per axis: smallest side with side*side >= spp. One sample when supersamping is off
    int side = 1;
    if (m_config.enableSuperSample) {
        while (side * side < m_config.samplesPerPixel) {
            side++;
        }
    }
    const float invCount = 1.f / static_cast<float>(side * side);
    const bool hdrPipeline = m_config.enableToneMapping ||
                             m_config.enableEnvironmentBackground ||
                             m_config.enableEnvironmentDiffuse;

    // With supersampling off there is exactly one sample and it must sit at the pixel center
    const SuperSamplerPattern pattern = m_config.enableSuperSample ? m_config.superSamplerPattern : SuperSamplerPattern::Grid; // off -> force grid

    // One RNG per call: each thread owns its own, so no shared state. Seeded by the band's first row, so a given thread count renders the same image every run.
    std::mt19937 rng(static_cast<unsigned>(rowBegin));

    Footprint eyeFootprint; // one sample step on the view plane, the same for every sample
    eyeFootprint.dDdx = camera.directionPerU() / static_cast<float>(width * side);
    eyeFootprint.dDdy = camera.directionPerV() / static_cast<float>(height * side);

    for (int j = rowBegin; j < rowEnd; j++) { // loop over rows, top to bottom
        for (int i = 0; i < width; i++) { // loop over columns, left to right
            glm::vec3 sum(0.f);
            for (int sy = 0; sy < side; sy++) {
                for (int sx = 0; sx < side; sx++) {
                    glm::vec2 offset = samplePosition(pattern, sx, sy, side, rng);
                    float u = (i + offset.x) / width;
                    float v = (j + offset.y) / height;
                    Ray ray = camera.generateRay(u, v);
                    const glm::vec3 sample = traceRay(scene, ray, 0, eyeFootprint, rng);
                    sum += hdrPipeline ? sample : glm::clamp(sample, 0.f, 1.f);
                    if (mask) {
                        SurfaceHit visibilityHit;
                        if (scene.intersect(ray, visibilityHit)) {
                            mask[j * width + i] = static_cast<std::uint8_t>(
                                std::min(255, static_cast<int>(mask[j * width + i]) + 255 / (side * side)));
                        }
                    }
                }
            }
            const glm::vec3 average = sum * invCount;
            const glm::vec3 display = toneMapAndEncode(average, m_config);
            imageData[j * width + i] = toRGBA(display);
        }
    }
}
