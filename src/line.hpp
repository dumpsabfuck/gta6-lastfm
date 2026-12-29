#pragma once

#include <nlohmann/json.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace lastfm {

// Whether the plugin draws the song on the HUD. The scripts always lay it out, and draw it too when this is false.
bool plugin_draws_line();

// What to draw from now on, from `tell_plugin` in hud_line.luau.
void show_line(const nlohmann::json& message);

// `add_picture` for the game's letters, which only whoever draws the song needs to have.
std::optional<std::string> add_letters(const std::string& name, uint32_t width, uint32_t height,
    const std::vector<uint8_t>& pixels);

} // namespace lastfm
