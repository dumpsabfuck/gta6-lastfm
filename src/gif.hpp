#pragma once

#include "png.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace lastfm {

// Pictures that take turns, all for the same time.
struct Animation {
    std::vector<Image> frames;
    double every = 0; // seconds
};

// What the file shows at equal times, from its first frame on, in no more than `most_frames`. A file that is cut counts
// up to its last whole frame. Without frames for anything else, and for a side longer than `longest_side`.
Animation read_gif(std::span<const uint8_t> file, uint32_t longest_side, size_t most_frames);

} // namespace lastfm
