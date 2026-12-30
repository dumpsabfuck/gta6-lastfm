#pragma once

#include "https.hpp"

#include <nlohmann/json.hpp>

#include <cstddef>
#include <functional>
#include <optional>
#include <string>

// Where Last.fm keeps the photos and the covers, each by a hash.
namespace lastfm {

inline const std::string kImageHost = "lastfm-img.freetls.fastly.net";

// `download` in https.hpp.
using GetPublic =
    std::function<std::optional<Download>(const std::string& host, const std::string& path, std::size_t most)>;

// Takes only the hash from the `image` of an answer, so nothing else in it gets into a request. Empty when there is no
// picture, or only the one Last.fm has for who has none. Throws when it isn't what Last.fm documents.
std::string find_image_hash(const nlohmann::json& images);

bool is_image_hash(const std::string& text);

std::string image_path(const std::string& size, const std::string& hash, const std::string& type);

// The same request may work later.
bool is_temporary(const std::optional<Download>& answer);

} // namespace lastfm
