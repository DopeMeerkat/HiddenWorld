#include "utils/imagefilter.h"
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdint>

namespace {

// Unified triangle filter g(x, a): radius max(1/a, 1), height min(a, 1)
float triangleWeight (float x, float a) {
    float radius = std::max(1.f / a, 1.f);
    float height = std::min(a, 1.f);
    float w = 1.f - std::abs(x) / radius;
    return w > 0.f ? w * height : 0.f;
}

// Resamples one scanline of k samples to m samples - h_prime pseudocode in slides
std::vector<glm::vec3> resampleLine(const std::vector<glm::vec3> &in, int m) {
    int k = static_cast<int>(in.size());
    float a = static_cast<float>(m) / k;
    float radius = std::max(1.f / a, 1.f);

    std::vector<glm::vec3> out(m);
    for (int x = 0; x < m; x++) {
        float center = x / a+ (1.f - a) / (2.f * a); // where output pixel x sits in the input
        int left = std::max(static_cast<int>(std::ceil(center - radius)), 0); // clamp to the line
        int right = std::min(static_cast<int>(std::floor(center + radius)), k - 1); // only in-bounds samples count

        glm::vec3 sum(0.f);
        float weightSum = 0.f;
        for (int i = left; i <= right; i++) {
            float w = triangleWeight(i - center, a);
            sum += w * in[i];
            weightSum += w;
        }
        out[x] = (weightSum > 0.f) ? sum / weightSum : glm::vec3(0.f); // normalize by the weights used actually
    }
    return out;
}

void freeImage(Image *img) {
    delete[] img->data;
    delete img;
}

} // namespace

// The image goes thru three sizes
// src:    src.width × src.height     (original)
// mid:    newW      × src.height     (after pass 1: width changed, height not yet)
// result: newW      × newH           (after pass 2: both changed)

Image *resizeImage(const Image &src, int newW, int newH) {
    // 1: only every row, src.width -> newW, keep as floats in [0, 255]
    std::vector<glm::vec3> mid(static_cast<size_t>(newW) * src.height);

    for (int y = 0; y < src.height; y++) {
        std::vector<glm::vec3> row(src.width);
        for(int x = 0; x < src.width; x++) {
            const RGBA &p = src.data[y * src.width + x];
            row[x] = glm::vec3(p.r, p.g, p.b); // copy the row into floats
        }

        std::vector<glm::vec3> resized = resampleLine(row, newW); // shrink it to newW

        for (int x = 0; x < newW; x++) {
            mid[y * newW + x] = resized[x]; // store at the same row but narrower
        }
    }

    // 2: every column of mid from src.height -> newH
    std::vector<glm::vec3> result(static_cast<size_t>(newW) * newH);
    for (int x = 0; x < newW; x++) {
        std::vector<glm::vec3> column(src.height);
        for (int y = 0; y < src.height; y++) {
            column[y] = mid[y * newW + x]; // gather column
        }
        std::vector<glm::vec3> resized = resampleLine(column, newH);
        for (int y = 0; y < newH; y++) {
            result[y * newW + x] = resized[y];
        }
    }

    // back to 8-bit, rounding to nearest
    Image *out = new Image;
    out->width = newW;
    out->height = newH;
    out->data = new RGBA[static_cast<size_t>(newW) * newH];
    for(int i = 0; i < newW * newH; i++) {
        glm::vec3 c = glm::clamp(result[i], 0.f, 255.f) + 0.5f;
        out->data[i].r = static_cast<uint8_t>(c.r);
        out->data[i].g = static_cast<uint8_t>(c.g);
        out->data[i].b = static_cast<uint8_t>(c.b);
        out->data[i].a = 255;
    }
    return out;
}

MipPyramid buildMipPyramid(const std::shared_ptr<Image> &original) {
    MipPyramid pyramid;
    pyramid.push_back(original); // lvl 0, shared

    // keep halving until the last level is 1 x 1
    for (int level = 1; pyramid.back()->width > 1 || pyramid.back()->height > 1; level++) {
        int w = std::max(1, static_cast<int>(original->width / std::pow(2, level)));
        int h = std::max(1, static_cast<int>(original->height / std::pow(2, level)));
        pyramid.push_back(std::shared_ptr<Image>(resizeImage(*original, w, h), freeImage));
    }
    return pyramid;
}

MipPyramid buildNormalMipPyramid(const std::shared_ptr<Image> &original) {
    MipPyramid pyramid = buildMipPyramid(original);

    for (size_t level = 1; level < pyramid.size(); level++) {
        Image &image = *pyramid[level];
        for (int i = 0; i < image.width * image.height; i++) {
            RGBA &pixel = image.data[i];
            glm::vec3 normal = 2.f * glm::vec3(pixel.r, pixel.g, pixel.b) / 255.f - glm::vec3(1.f);
            float length = glm::length(normal);
            normal = length > 1e-8f ? normal / length : glm::vec3(0.f, 0.f, 1.f);

            glm::vec3 color = 255.f * 0.5f * (normal + glm::vec3(1.f));
            color = glm::clamp(color, 0.f, 255.f) + 0.5f;
            pixel.r = static_cast<uint8_t>(color.r);
            pixel.g = static_cast<uint8_t>(color.g);
            pixel.b = static_cast<uint8_t>(color.b);
        }
    }

    return pyramid;
}
