#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace lastfm {

std::optional<std::string> read_file(const std::filesystem::path& path);

// Replaces the whole file at once, so a crash never leaves half of it.
bool write_file(const std::filesystem::path& path, const std::string& data);

} // namespace lastfm
