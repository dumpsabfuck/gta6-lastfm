#include "photo.hpp"

#include "crop.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <span>
#include <utility>

namespace lastfm {

namespace {

constexpr uint32_t kFoundSide = 500; // the size we ask for
constexpr uint32_t kLargeSide = 312; // two pixels to a unit of app_page.luau
constexpr uint32_t kSmallSide = 152;

// A photo that moves, in its smaller size, because every frame stays in the memory of the game.
constexpr uint32_t kMovingSide = 170; // the size we ask for
constexpr uint32_t kSmallMovingSide = 72;
constexpr size_t kMostFrames = 100;
constexpr size_t kLongestMovingFile = 4 * 1024 * 1024;

std::span<const uint8_t> bytes_of(const std::string& file)
{
    return {reinterpret_cast<const uint8_t*>(file.data()), file.size()};
}

Photo keep_still(const Image& image)
{
    return image.pixels.empty() ? Photo{} : Photo{cut_circle(image, kLargeSide), cut_circle(image, kSmallSide)};
}

// The first frame, in the best size that has it near the start of the file, which may be of many megabytes.
std::optional<Photo> find_first_frame(const GetPublic& get, const std::string& hash)
{
    for (const char* const size : {"500x500", "300x300", "avatar170s"}) {
        const auto file = get(kImageHost, image_path(size, hash, "gif"), kLongestAnswer);
        if (is_temporary(file)) {
            return std::nullopt;
        }
        const Animation animation = read_gif(bytes_of(file->body), kFoundSide, 1);
        if (!animation.frames.empty()) {
            return keep_still(animation.frames.front());
        }
    }
    return Photo{};
}

std::optional<Photo> find_gif(const GetPublic& get, const std::string& hash)
{
    const auto file = get(kImageHost, image_path("avatar170s", hash, "gif"), kLongestMovingFile);
    if (is_temporary(file)) {
        return std::nullopt;
    }
    if (file->body.size() < kLongestMovingFile) { // or it is cut, and would jump back halfway
        const Animation animation = read_gif(bytes_of(file->body), kMovingSide, kMostFrames);
        if (animation.frames.size() > 1) {
            return arrange(animation);
        }
    }
    return find_first_frame(get, hash);
}

} // namespace

std::optional<Photo> find_photo(const LastfmApi& api, const GetPublic& get, const std::string& user)
{
    try {
        const Response info = api.get("user.getInfo", {{"user", user}});
        if (info.is_temporary()) {
            return std::nullopt;
        }
        const std::string hash = find_image_hash(info.body.at("user").at("image"));
        if (hash.empty()) {
            return Photo{};
        }

        // The server turns the other formats into this one, except for a GIF, and then says where that is.
        const auto file = get(kImageHost, image_path("500x500", hash, "png"), kLongestAnswer);
        if (is_temporary(file)) {
            return std::nullopt;
        }
        if (file->status >= 300 && file->status < 400) {
            return find_gif(get, hash);
        }
        return keep_still(read_png({file->body.begin(), file->body.end()}, kFoundSide));
    } catch (const std::exception&) { // an answer that isn't what Last.fm documents
        return Photo{};
    }
}

namespace {

Image arrange_in_circles(const std::vector<Image>& frames, uint32_t side, uint32_t columns, uint32_t rows)
{
    const uint32_t cell = side + 2 * kPhotoMargin;
    Image sheet{columns * cell, rows * cell, std::vector<uint8_t>(size_t{columns} * cell * rows * cell * 4)};
    for (size_t i = 0; i < frames.size(); ++i) {
        const Image circle = cut_circle(frames[i], side);
        const size_t left = i % columns * cell;
        const size_t top = i / columns * cell;
        for (uint32_t y = 0; y < cell; ++y) {
            for (uint32_t x = 0; x < cell; ++x) {
                const uint32_t from_x = std::clamp(x, kPhotoMargin, side) - kPhotoMargin;
                const uint32_t from_y = std::clamp(y, kPhotoMargin, side) - kPhotoMargin;
                uint8_t* pixel = &sheet.pixels[((top + y) * sheet.width + left + x) * 4];
                std::copy_n(&circle.pixels[(size_t{from_y} * side + from_x) * 4], 4, pixel);
                if (from_x + kPhotoMargin != x || from_y + kPhotoMargin != y) { // only the color, like in cut_circle
                    pixel[3] = 0;
                }
            }
        }
    }
    return sheet;
}

} // namespace

Photo arrange(const Animation& animation)
{
    const auto frames = static_cast<uint32_t>(animation.frames.size());
    const auto columns = static_cast<uint32_t>(std::ceil(std::sqrt(frames)));
    const uint32_t rows = (frames + columns - 1) / columns;
    return {
        .large = arrange_in_circles(animation.frames, kMovingSide, columns, rows),
        .small = arrange_in_circles(animation.frames, kSmallMovingSide, columns, rows),
        .frames = frames,
        .columns = columns,
        .rows = rows,
        .every = animation.every,
    };
}

PhotoFinder::PhotoFinder(LastfmApi api, GetPublic get)
    : Finder([api = std::move(api), get = std::move(get)](
                 const std::string& user) { return find_photo(api, get, user); })
{
}

} // namespace lastfm
