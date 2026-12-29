#pragma once

#include "lastfm_api.hpp"

#include <cstddef>
#include <optional>
#include <string>

namespace lastfm {

constexpr std::size_t kLongestAnswer = 1024 * 1024; // more than this counts as no answer

// The Transport that talks to the real Last.fm.
std::optional<std::string> send_https(Verb verb, const std::string& form);

// Gets what is public at an address of another server.
std::optional<std::string> get_https(const std::string& host, const std::string& path);

struct Download {
    int status = 0; // 301 and the like too, because nothing goes after them
    std::string body;
};

// Gets the first `most` bytes of a public file, or all of it when it is shorter.
std::optional<Download> download(const std::string& host, const std::string& path, std::size_t most);

} // namespace lastfm
