#pragma once

#include "lastfm_api.hpp"

namespace lastfm {

// The Transport that talks to the real Last.fm.
std::optional<std::string> send_https(Verb verb, const std::string& form);

} // namespace lastfm
