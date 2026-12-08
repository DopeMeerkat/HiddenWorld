#pragma once
#include "utils/imagereader.h"
#include <memory>
#include <vector>

// Index = mip level. Level 0 is the original image, the last level is 1x1.
using MipPyramid = std::vector<std::shared_ptr<Image>>;

// Resizes src to newW x newH using the separable triangle filter.
// Works for any size (up or down). The caller owns the result (delete[] data, then delete).
Image *resizeImage(const Image &src, int newW, int newH);

// Each mip level is downsampled from the ORIGINAL, not from the previous level.
MipPyramid buildMipPyramid(const std::shared_ptr<Image> &original);

MipPyramid buildNormalMipPyramid(const std::shared_ptr<Image> &original);
