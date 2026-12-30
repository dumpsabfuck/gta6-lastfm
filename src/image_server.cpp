#include "image_server.hpp"

#include <algorithm>
#include <string_view>

namespace lastfm {

namespace {

constexpr std::string_view kPlaces[] = { // the same server has two names
    "https://lastfm-img.freetls.fastly.net/i/u/",
    "https://lastfm.freetls.fastly.net/i/u/",
};
constexpr std::string_view kNoImages[] = { // for who never chose one
    "818148bf682d429dc215c1705eb27b98",    // a gray person
    "2a96cbd8b46e442fc41c2b86b821562f",    // a star
};
constexpr size_t kHashLength = kNoImages[0].size();

} // namespace

std::string find_image_hash(const nlohmann::json& images)
{
    for (const nlohmann::json& image : images) { // the same one in many sizes
        const std::string address = image.at("#text");
        if (std::ranges::none_of(kPlaces, [&](std::string_view place) { return address.starts_with(place); })) {
            continue;
        }
        const std::string hash = address.substr(address.rfind('/') + 1, kHashLength);
        if (is_image_hash(hash)) {
            return std::ranges::contains(kNoImages, hash) ? "" : hash;
        }
    }
    return "";
}

bool is_image_hash(const std::string& text)
{
    return text.size() == kHashLength && text.find_first_not_of("0123456789abcdef") == std::string::npos;
}

std::string image_path(const std::string& size, const std::string& hash, const std::string& type)
{
    return "/i/u/" + size + "/" + hash + "." + type;
}

bool is_temporary(const std::optional<Download>& answer)
{
    return !answer || answer->status == 429 || answer->status >= 500;
}

} // namespace lastfm
