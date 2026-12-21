#pragma once

#include "lastfm_api.hpp"

#include <filesystem>
#include <optional>

namespace lastfm {

// The session opens the player's account, so it is stored encrypted for their Windows user.
std::optional<Session> load_session(const std::filesystem::path& file);
bool save_session(const std::filesystem::path& file, const Session& session);

} // namespace lastfm
