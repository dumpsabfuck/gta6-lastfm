#pragma once

#include "png.hpp"

#include <nlohmann/json.hpp>

#include <optional>
#include <string>

namespace lastfm {

// Whether the plugin draws the song on the HUD. The scripts always lay it out, and draw it too when this is false.
bool plugin_draws_line();

// What to draw from now on, from `tell_plugin` in hud_line.luau.
void show_line(const nlohmann::json& message);

// `add_picture` for the game's letters, which only whoever draws the song needs to have.
std::optional<std::string> add_letters(const std::string& name, const Image& image);

} // namespace lastfm
