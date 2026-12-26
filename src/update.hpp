#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace lastfm {

// Where the player gets the latest version.
inline constexpr char kDownloadPage[] = "https://github.com/dumpsabfuck/gta6-lastfm/releases/latest";

// Whether `answer`, what GitHub says about the latest release, is of a version newer than `version`.
bool is_newer(const std::optional<std::string>& answer, std::string_view version);

// Asks GitHub whether there is a version newer than `version`.
bool check_for_update(std::string_view version);

} // namespace lastfm
