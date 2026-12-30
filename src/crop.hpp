#pragma once

#include "png.hpp"

#include <cstdint>

namespace lastfm {

// The middle of the picture, in a square `side` pixels wide with round corners.
Image cut_rounded(const Image& image, uint32_t side, double radius);

// The same, in a circle.
Image cut_circle(const Image& image, uint32_t side);

} // namespace lastfm
