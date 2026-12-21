#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace lastfm {

// Gives the game a picture, in RGBA, and returns its key the way VISE's scripts write it. Nothing when VISE can't.
std::optional<std::string> add_picture(const std::string& name, uint32_t width, uint32_t height,
    const std::vector<uint8_t>& pixels);

} // namespace lastfm
