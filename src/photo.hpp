#pragma once

#include "gif.hpp"
#include "https.hpp"
#include "lastfm_api.hpp"
#include "png.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <future>
#include <memory>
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
};
inline constexpr uint32_t kPhotoMargin = 1; // pixels, only in a photo that moves

// `download` in https.hpp.
using GetPublic =
    std::function<std::optional<Download>(const std::string& host, const std::string& path, std::size_t most)>;

// Nothing when there was no answer, and asking later may work.
std::optional<Photo> find_photo(const LastfmApi& api, const GetPublic& get, const std::string& user);

// The middle of the picture, in a circle `side` pixels wide.
Image cut_circle(const Image& image, uint32_t side);

// The frames in circles, in the two sizes.
Photo arrange(const Animation& animation);

// Looks for the photo of each account on a thread of its own, so that nothing waits for it.
class PhotoFinder {
public:
    PhotoFinder(LastfmApi api, GetPublic get);

    // The photo of who is signed in now, or null while there is none to show.
    std::shared_ptr<const Photo> step(double clock, const std::string& user);

private:
    void start();

    LastfmApi api_;
    GetPublic get_;
    std::string user_;
    std::future<std::optional<Photo>> search_;
    std::shared_ptr<const Photo> photo_;
    bool is_over_ = true; // there is nothing else to ask about `user_`
    double next_try_ = 0;
    double delay_ = 0;
};

} // namespace lastfm
