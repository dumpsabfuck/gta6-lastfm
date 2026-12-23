#pragma once

#include <pengvin_mod.h>

namespace lastfm {

// PengVIn's functions, for the code that has no other way to reach them. A copy, because the worker may still be
// asking for something when PengVIn takes its own away.
inline pengvin_host_api_t pengvin{};

// What PengVIn calls each frame, straight from its own tick: see `call_every_frame`.
void run_frame(double elapsed) noexcept;

// What PengVIn calls each time it draws over the game: see `plugin_draws_line`.
void draw_line(const pengvin_overlay_t& overlay);

} // namespace lastfm
