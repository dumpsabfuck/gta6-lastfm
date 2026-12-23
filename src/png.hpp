#pragma once

#include <cstdint>
#include <vector>

namespace lastfm {

struct Image {
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<uint8_t> pixels; // RGBA
};

// Only what tools/make_hud.py writes: 8 bits, RGBA, not interlaced. Empty for anything else.
Image read_png(const std::vector<uint8_t>& file);

} // namespace lastfm
