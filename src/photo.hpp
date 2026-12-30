#pragma once

#include "finder.hpp"
#include "gif.hpp"
#include "image_server.hpp"
#include "lastfm_api.hpp"
#include "png.hpp"

#include <cstdint>
#include <optional>
#include <string>

namespace lastfm {

// The player's photo on Last.fm, cut in a circle. Without pixels when there is none.
//
// One that moves has all of its frames in the same picture, in rows, so that the game takes it only once. There is a
// margin around each, or the game would mix it with the ones next to it.
struct Photo {
    Image large;
    Image small;
    uint32_t frames = 1;
    uint32_t columns = 1;
    uint32_t rows = 1;
    double every = 0; // seconds of each frame

    bool is_empty() const { return large.pixels.empty(); }
};
inline constexpr uint32_t kPhotoMargin = 1; // pixels, only in a photo that moves

// Nothing when there was no answer, and asking later may work.
std::optional<Photo> find_photo(const LastfmApi& api, const GetPublic& get, const std::string& user);

// The frames in circles, in the two sizes.
Photo arrange(const Animation& animation);

// Looks for the photo of who is signed in.
class PhotoFinder : public Finder<Photo> {
public:
    PhotoFinder(LastfmApi api, GetPublic get);
};

} // namespace lastfm
