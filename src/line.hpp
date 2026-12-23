#pragma once

#include <nlohmann/json.hpp>

namespace lastfm {

// Whether the plugin draws the song on the HUD. The scripts always lay it out, and draw it too when this is false.
bool plugin_draws_line();

// What to draw from now on, from `tell_plugin` in hud_line.luau.
void show_line(const nlohmann::json& message);

} // namespace lastfm
