#include "photo.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <exception>
#include <span>
#include <string_view>
#include <thread>
#include <utility>

namespace lastfm {

namespace {

using nlohmann::json;

const std::string kHost = "lastfm-img.freetls.fastly.net";
constexpr std::string_view kPlaces[] = { // the same server has two names
    "https://lastfm-img.freetls.fastly.net/i/u/",
    "https://lastfm.freetls.fastly.net/i/u/",
};
constexpr std::string_view kNoPhotos[] = { // for who never chose one
    "818148bf682d429dc215c1705eb27b98",    // a gray person
    "2a96cbd8b46e442fc41c2b86b821562f",    // a star
};
constexpr size_t kHashLength = kNoPhotos[0].size();

constexpr uint32_t kFoundSide = 500; // the size we ask for
constexpr uint32_t kLargeSide = 312; // two pixels to a unit of app_page.luau
constexpr uint32_t kSmallSide = 152;

// A photo that moves, in its smaller size, because every frame stays in the memory of the game.
constexpr uint32_t kMovingSide = 170; // the size we ask for
constexpr uint32_t kSmallMovingSide = 72;
constexpr size_t kMostFrames = 100;
constexpr size_t kLongestMovingFile = 4 * 1024 * 1024;

constexpr double kFirstDelay = 60;
constexpr double kDelayGrowth = 4;
constexpr double kLongestDelay = 15 * 60;

// Takes only the hash from the answer, so nothing else in it gets into a request. Empty when there is no photo.
std::string find_hash(const json& body)
{
    for (const json& image : body.at("user").at("image")) { // the same one in many sizes
        const std::string address = image.at("#text");
        if (std::ranges::none_of(kPlaces, [&](std::string_view place) { return address.starts_with(place); })) {
            continue;
        }
        const std::string hash = address.substr(address.rfind('/') + 1, kHashLength);
        if (hash.size() == kHashLength && hash.find_first_not_of("0123456789abcdef") == std::string::npos) {
            return std::ranges::contains(kNoPhotos, hash) ? "" : hash;
        }
    }
    return "";
}

std::string address_of(const std::string& size, const std::string& hash, const std::string& type)
{
    return "/i/u/" + size + "/" + hash + "." + type;
}

// The same request may work later.
bool is_temporary(const std::optional<Download>& answer)
{
    return !answer || answer->status == 429 || answer->status >= 500;
}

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
        const auto file = get(kHost, address_of(size, hash, "gif"), kLongestAnswer);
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
    const auto file = get(kHost, address_of("avatar170s", hash, "gif"), kLongestMovingFile);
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

// The average color of a part of the picture, with what is transparent counting less.
std::array<double, 4> average(const Image& image, double left, double top, double right, double bottom)
{
    double red = 0;
    double green = 0;
    double blue = 0;
    double alpha = 0;
    for (auto y = static_cast<uint32_t>(top); y < bottom; ++y) {
        const double height = std::min(y + 1.0, bottom) - std::max<double>(y, top);
        for (auto x = static_cast<uint32_t>(left); x < right; ++x) {
            const double width = std::min(x + 1.0, right) - std::max<double>(x, left);
            const uint8_t* pixel = &image.pixels[(size_t{y} * image.width + x) * 4];
            const double weight = width * height * pixel[3];
            red += pixel[0] * weight;
            green += pixel[1] * weight;
            blue += pixel[2] * weight;
            alpha += weight;
        }
    }
    if (alpha == 0) {
        return {};
    }
    return {red / alpha, green / alpha, blue / alpha, alpha / ((right - left) * (bottom - top))};
}

} // namespace

std::optional<Photo> find_photo(const LastfmApi& api, const GetPublic& get, const std::string& user)
{
    try {
        const Response info = api.get("user.getInfo", {{"user", user}});
        if (info.is_temporary()) {
            return std::nullopt;
        }
        const std::string hash = find_hash(info.body);
        if (hash.empty()) {
            return Photo{};
        }

        // The server turns the other formats into this one, except for a GIF, and then says where that is.
        const auto file = get(kHost, address_of("500x500", hash, "png"), kLongestAnswer);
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

Image cut_circle(const Image& image, uint32_t side)
{
    const double scale = static_cast<double>(std::min(image.width, image.height)) / side;
    const double reach = std::max(scale, 1.0) / 2; // no less than a pixel, or a small photo would come out in squares
    const double radius = side / 2.0;
    Image circle{side, side, std::vector<uint8_t>(size_t{side} * side * 4)};
    for (uint32_t y = 0; y < side; ++y) {
        for (uint32_t x = 0; x < side; ++x) {
            const double across = x + 0.5 - radius;
            const double down = y + 0.5 - radius;
            const double from_x = image.width / 2.0 + across * scale;
            const double from_y = image.height / 2.0 + down * scale;
            const auto color = average(image, std::max(from_x - reach, 0.0), std::max(from_y - reach, 0.0),
                std::min<double>(from_x + reach, image.width), std::min<double>(from_y + reach, image.height));

            // Half a pixel inside the picture, so that the edge is as soft where it touches the sides.
            const double coverage = std::clamp(radius - std::hypot(across, down), 0.0, 1.0);
            uint8_t* pixel = &circle.pixels[(size_t{y} * side + x) * 4];
            for (size_t i = 0; i < 3; ++i) { // outside of the circle too, or the edge would get darker when scaled
                pixel[i] = static_cast<uint8_t>(std::lround(color[i]));
            }
            pixel[3] = static_cast<uint8_t>(std::lround(color[3] * coverage));
        }
    }
    return circle;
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

PhotoFinder::PhotoFinder(LastfmApi api, GetPublic get) : api_(std::move(api)), get_(std::move(get)) {}

std::shared_ptr<const Photo> PhotoFinder::step(double clock, const std::string& user)
{
    if (user != user_) {
        user_ = user;
        search_ = {}; // one that is still going is for the other account
        photo_.reset();
        is_over_ = false;
        next_try_ = clock;
        delay_ = kFirstDelay;
    }

    if (search_.valid()) {
        if (search_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
            return nullptr;
        }
        if (auto photo = search_.get()) {
            is_over_ = true;
            if (!photo->large.pixels.empty()) {
                photo_ = std::make_shared<const Photo>(std::move(*photo));
            }
        } else {
            next_try_ = clock + delay_;
            delay_ = std::min(delay_ * kDelayGrowth, kLongestDelay);
        }
    } else if (!is_over_ && clock >= next_try_) {
        start();
    }
    return photo_;
}

// Not with std::async, whose future would wait for the answer when it is let go.
void PhotoFinder::start()
{
    std::packaged_task<std::optional<Photo>()> search(
        [api = api_, get = get_, user = user_] { return find_photo(api, get, user); });
    search_ = search.get_future();
    std::thread(std::move(search)).detach();
}

} // namespace lastfm
