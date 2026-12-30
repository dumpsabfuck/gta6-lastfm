#pragma once

#include "png.hpp"

#include <expected>
#include <string>

namespace lastfm {

enum class PictureProblem {
    not_ready, // the game is still loading
    refused,
};

// Gives the game a picture, in RGBA, and returns its key the way VISE's scripts write it.
std::expected<std::string, PictureProblem> add_picture(const std::string& name, const Image& image);

} // namespace lastfm
