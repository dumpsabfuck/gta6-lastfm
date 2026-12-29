#pragma once

#include <cstdint>
#include <vector>

namespace lastfm {

struct Image {
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<uint8_t> pixels; // RGBA
};

// Only what tools/make_hud.py and Last.fm write: 8 bits, RGBA, not interlaced. Empty for anything else, and for a
// picture with a side longer than `longest_side`, which limits how much memory a file from the internet can take.
Image read_png(const std::vector<uint8_t>& file, uint32_t longest_side = 4096);

} // namespace lastfm
