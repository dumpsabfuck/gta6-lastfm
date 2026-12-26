#pragma once

#include "lastfm_api.hpp"

namespace lastfm {

// The Transport that talks to the real Last.fm.
std::optional<std::string> send_https(Verb verb, const std::string& form);

// Gets what is public at an address of another server.
std::optional<std::string> get_https(const std::string& host, const std::string& path);

} // namespace lastfm
