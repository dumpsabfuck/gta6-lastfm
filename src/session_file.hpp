#pragma once

#include "lastfm_api.hpp"

#include <filesystem>
#include <optional>

namespace lastfm {

// The session opens the player's account, so on Windows it is stored encrypted for their user.
// On Linux it isn't encrypted, only closed to the other users.
std::optional<Session> load_session(const std::filesystem::path& file);
bool save_session(const std::filesystem::path& file, const Session& session);

} // namespace lastfm
