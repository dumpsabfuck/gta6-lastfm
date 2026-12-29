#pragma once

#include <cstdint>
#include <expected>
#include <string>
#include <vector>

namespace lastfm {

enum class PictureProblem {
    not_ready, // the game is still loading
    refused,
};

// Gives the game a picture, in RGBA, and returns its key the way VISE's scripts write it.
std::expected<std::string, PictureProblem> add_picture(const std::string& name, uint32_t width, uint32_t height,
    const std::vector<uint8_t>& pixels);

} // namespace lastfm
