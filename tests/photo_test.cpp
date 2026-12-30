#include "photo.hpp"

#include "crop.hpp"
#include "fake_lastfm.hpp"
#include "gif_file.hpp"
#include "png_file.hpp"

#include <doctest/doctest.h>

#include <array>
#include <atomic>
#include <chrono>
#include <future>
#include <map>
#include <mutex>
#include <thread>

using namespace lastfm;
using nlohmann::json;

namespace {

const std::string kHash = "0123456789abcdef0123456789abcdef";
const std::string kAddress = "https://lastfm-img.freetls.fastly.net/i/u/";

json images(const std::string& address)
{
    return {{{"size", "small"}, {"#text", address}}, {{"size", "large"}, {"#text", address}}};
}

std::array<int, 4> pixel(const Image& image, size_t x, size_t y)
{
    const uint8_t* at = &image.pixels.at((y * image.width + x) * 4);
    return {at[0], at[1], at[2], at[3]};
}

Image one_color(uint32_t width, uint32_t height, const std::array<uint8_t, 4>& color)
{
    Image image{width, height, {}};
    for (uint32_t i = 0; i < width * height; ++i) {
        image.pixels.insert(image.pixels.end(), color.begin(), color.end());
    }
    return image;
}

// Last.fm and the server of the pictures, asked from the finder's own thread.
struct Internet {
    FakeLastfm web;
    std::mutex mutex; // the pictures wait while a test has this
    std::optional<std::string> file = as_text(make_png(2, 2, one_color(2, 2, {200, 100, 50, 255}).pixels));
    std::map<std::string, std::string> gifs; // by size, of a photo that is a GIF
    int status = 200;
    std::vector<std::string> asked;
    std::atomic<int> answers = 0;

    GetPublic get()
    {
        return [this](const std::string& host, const std::string& path, size_t most) -> std::optional<Download> {
            const std::lock_guard lock(mutex);
            asked.push_back(host + path);
            ++answers;
            if (!file) {
                return std::nullopt;
            }
            if (gifs.empty()) {
                return Download{status, file->substr(0, most)};
            }
            if (!path.ends_with(".gif")) {
                return Download{301, ""};
            }
            if (status != 200) {
                return Download{status, ""};
            }
            const auto gif = gifs.find(path.substr(5, path.rfind('/') - 5));
            return gif == gifs.end() ? Download{404, ""} : Download{206, gif->second.substr(0, most)};
        };
    }
    std::optional<Photo> find() { return find_photo(web.api(), get(), "player"); }
};

// Each frame of a single color, which is a grey of its number.
std::string make_gif(int side, int frames, int delay = 10)
{
    GifFile::Palette greys;
    for (int color = 0; color < 256; ++color) {
        greys.insert(greys.end(), 3, static_cast<uint8_t>(color));
    }
    GifFile file(side, side, greys);
    for (int i = 0; i < frames; ++i) {
        const std::vector<uint8_t> colors(static_cast<size_t>(side * side), static_cast<uint8_t>(i + 1));
        file.add({.width = side, .height = side, .colors = colors, .delay = delay}, 8);
    }
    file.end();
    return file.text();
}

std::string address(const std::string& size, const std::string& type)
{
    return "lastfm-img.freetls.fastly.net/i/u/" + size + "/" + kHash + "." + type;
}

// What the finder says when the search that `step` starts at `clock` is over.
std::shared_ptr<const Photo> look(PhotoFinder& finder, double clock, const std::string& user)
{
    std::shared_ptr<const Photo> photo;
    for (int i = 0; i < 50 && !photo; ++i) {
        photo = finder.step(clock, user);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return photo;
}

} // namespace

TEST_CASE("the photo comes in the two sizes of the app")
{
    Internet internet;
    internet.web.images = images(kAddress + "34s/" + kHash + ".jpg");
    const auto photo = internet.find();
    REQUIRE(photo);
    CHECK(internet.web.sent("user.getInfo").at(0).at("user") == "player");
    CHECK(internet.asked == std::vector<std::string>{"lastfm-img.freetls.fastly.net/i/u/500x500/" + kHash + ".png"});
    CHECK(photo->large.width == 312);
    CHECK(photo->large.height == 312);
    CHECK(photo->large.pixels.size() == 312 * 312 * 4);
    CHECK(photo->small.width == 152);
    CHECK(pixel(photo->small, 68, 68) == std::array{200, 100, 50, 255});
}

TEST_CASE("the photo is found by the other name of the server too")
{
    Internet internet;
    internet.web.images = images("https://lastfm.freetls.fastly.net/i/u/34s/" + kHash + ".png");
    const auto photo = internet.find();
    REQUIRE(photo);
    CHECK(photo->large.width == 312);
}

TEST_CASE("who has no photo, or an address that isn't of one, has nothing asked for")
{
    Internet internet;
    for (const std::string& address : {
             std::string(),
             kAddress + "300x300/2a96cbd8b46e442fc41c2b86b821562f.png",
             kAddress + "300x300/818148bf682d429dc215c1705eb27b98.png",
             "http://lastfm.freetls.fastly.net/i/u/300x300/" + kHash + ".png",
             "https://lastfm.freetls.fastly.net.example.com/i/u/300x300/" + kHash + ".png",
             "https://example.com/i/u/300x300/" + kHash + ".png",
             kAddress + "300x300/" + kHash.substr(1) + ".png",
             kAddress + "300x300/0123456789abcdef\"\nurl = \"a.png",
             kAddress + "300x300/0123456789ABCDEF0123456789ABCDEF.png",
             kAddress + kHash + "/",
         }) {
        CAPTURE(address);
        internet.web.images = images(address);
        const auto photo = internet.find();
        REQUIRE(photo);
        CHECK(photo->large.pixels.empty());
    }
    for (const json& nonsense :
        {json(), json(5), json("text"), json{{"#text", 5}}, json::array({5}), json::array({{{"size", "small"}}})}) {
        CAPTURE(nonsense.dump());
        internet.web.images = nonsense;
        const auto photo = internet.find();
        REQUIRE(photo);
        CHECK(photo->large.pixels.empty());
    }
    CHECK(internet.asked.empty());

    // Whatever surrounds the hash stays out of the request.
    internet.web.images = images(kAddress + "../a b\"\n/" + kHash + ".png\"\nurl = \"b");
    CHECK(internet.find());
    CHECK(internet.asked == std::vector<std::string>{"lastfm-img.freetls.fastly.net/i/u/500x500/" + kHash + ".png"});
}

TEST_CASE("only the lack of an answer is worth asking again")
{
    Internet internet;
    internet.web.is_offline = true;
    CHECK_FALSE(internet.find());
    internet.web.is_offline = false;
    internet.web.errors["user.getInfo"] = ApiError::rate_limited;
    CHECK_FALSE(internet.find());
    internet.web.errors["user.getInfo"] = ApiError::invalid_parameters;
    CHECK(internet.find());
    internet.web.errors.clear();
    internet.file.reset();
    CHECK_FALSE(internet.find());

    for (const std::string& file : {std::string(), std::string("GIF89a"), std::string("{\"error\": 404}"),
             as_text(make_png(501, 1, std::vector<uint8_t>(501 * 4))), as_text(make_png(100, 100, {}))}) {
        internet.file = file;
        const auto photo = internet.find();
        REQUIRE(photo);
        CHECK(photo->large.pixels.empty());
    }
}

TEST_CASE("a server with a problem is asked again, and one that says no isn't")
{
    Internet internet;
    for (const int status : {429, 500, 503}) {
        CAPTURE(status);
        internet.status = status;
        internet.gifs.clear();
        CHECK_FALSE(internet.find());
        internet.gifs["avatar170s"] = "GIF89a";
        CHECK_FALSE(internet.find());
    }
    internet.gifs.clear();
    for (const int status : {400, 403, 404}) {
        CAPTURE(status);
        internet.status = status;
        internet.file = "no";
        const auto photo = internet.find();
        REQUIRE(photo);
        CHECK(photo->large.pixels.empty());
    }
}

TEST_CASE("a photo that is a GIF has its frames side by side, each in a circle")
{
    Internet internet;
    internet.gifs["avatar170s"] = make_gif(170, 7, 20);
    const auto photo = internet.find();
    REQUIRE(photo);
    CHECK(internet.asked == std::vector{address("500x500", "png"), address("avatar170s", "gif")});
    CHECK(photo->frames == 7);
    CHECK(photo->columns == 3);
    CHECK(photo->rows == 3);
    CHECK(photo->every == doctest::Approx(0.2));
    CHECK(photo->large.width == 3 * 172);
    CHECK(photo->large.height == 3 * 172);
    CHECK(photo->small.width == 3 * 74);
    CHECK(photo->small.height == 3 * 74);
    for (const Image* sheet : {&photo->large, &photo->small}) {
        const size_t cell = sheet->width / 3;
        for (size_t i = 0; i < 9; ++i) {
            CAPTURE(i);
            const size_t left = i % 3 * cell;
            const size_t top = i / 3 * cell;
            const int grey = static_cast<int>(i) + 1;
            CHECK(pixel(*sheet, left + cell / 2, top + cell / 2)
                == (i < 7 ? std::array{grey, grey, grey, 255} : std::array{0, 0, 0, 0}));
            for (size_t at = 0; at < cell && i < 7; ++at) { // the margin has the color, and can't be seen
                for (const size_t edge : {size_t{0}, cell - 1}) {
                    CHECK(pixel(*sheet, left + at, top + edge) == std::array{grey, grey, grey, 0});
                    CHECK(pixel(*sheet, left + edge, top + at) == std::array{grey, grey, grey, 0});
                }
            }
            CHECK((i >= 7 || pixel(*sheet, left + cell / 2, top + 1)[3] > 0)); // and the circle starts after it
        }
    }
}

TEST_CASE("a frame that moves is as sharp as in the file")
{
    Animation animation{{Image{170, 170, {}}, one_color(170, 170, {9, 9, 9, 255})}, 0.1};
    for (int i = 0; i < 170 * 170; ++i) {
        const auto color = static_cast<uint8_t>(i * 7);
        animation.frames[0].pixels.insert(animation.frames[0].pixels.end(), {color, color, color, 255});
    }
    const Photo photo = arrange(animation);
    for (size_t x = 1; x < 169; ++x) {
        CHECK(pixel(photo.large, x + kPhotoMargin, 85 + kPhotoMargin) == pixel(animation.frames[0], x, 85));
    }
}

TEST_CASE("a photo with many frames still fits the game's largest picture")
{
    Internet internet;
    internet.gifs["avatar170s"] = make_gif(8, 250);
    const auto photo = internet.find();
    REQUIRE(photo);
    CHECK(photo->frames == 100);
    CHECK(photo->every == doctest::Approx(0.25));
    CHECK(photo->large.width <= 4096);
    CHECK(photo->large.height <= 4096);
}

TEST_CASE("a GIF that is too long, or has a single frame, is still, in the best size")
{
    const std::string filler(5 * 1024 * 1024, '\0');
    const std::string large = make_gif(300, 3);
    Internet internet;
    const auto check_still = [&](int grey) {
        internet.asked.clear();
        const auto photo = internet.find();
        REQUIRE(photo);
        CHECK(photo->frames == 1);
        CHECK(photo->large.width == 312);
        CHECK(photo->small.width == 152);
        CHECK(pixel(photo->large, 156, 156) == std::array{grey, grey, grey, 255});
        return internet.asked.size();
    };

    internet.gifs = {{"avatar170s", make_gif(170, 3) + filler}, {"500x500", large + filler}};
    CHECK(check_still(1) == 3);
    internet.gifs["avatar170s"] = make_gif(170, 1);
    CHECK(check_still(1) == 3);

    internet.gifs["500x500"] = "GIF89a"; // or what comes before its first frame is too long
    internet.gifs["300x300"] = large;
    CHECK(check_still(1) == 4);
    internet.gifs.erase("500x500");
    internet.gifs.erase("300x300");
    CHECK(check_still(1) == 5);

    internet.gifs["avatar170s"] = filler;
    const auto photo = internet.find();
    REQUIRE(photo); // which nobody asks for again
    CHECK(photo->large.pixels.empty());
}

TEST_CASE("the circle is opaque inside, transparent outside and soft between them")
{
    const Image circle = cut_circle(one_color(500, 500, {200, 100, 50, 255}), 136);
    CHECK(circle.width == 136);
    CHECK(circle.height == 136);
    int soft = 0;
    for (size_t y = 0; y < 136; ++y) {
        for (size_t x = 0; x < 136; ++x) {
            const auto [red, green, blue, alpha] = pixel(circle, x, y);
            CHECK(std::array{red, green, blue} == std::array{200, 100, 50}); // the edge isn't darker
            CHECK(alpha == pixel(circle, 135 - x, y)[3]);
            CHECK(alpha == pixel(circle, y, x)[3]);
            soft += alpha > 0 && alpha < 255;
        }
    }
    CHECK(pixel(circle, 0, 0)[3] == 0);
    CHECK(pixel(circle, 19, 19)[3] == 0);
    CHECK(pixel(circle, 21, 21)[3] == 255);
    CHECK(pixel(circle, 68, 1)[3] == 255);
    CHECK(soft > 300);
}

TEST_CASE("the circle has the middle of the picture, without mixing in what is transparent")
{
    Image wide = one_color(30, 10, {255, 0, 0, 255});
    for (size_t y = 0; y < 10; ++y) {
        for (size_t x = 10; x < 20; ++x) {
            const bool is_seen = x % 2 == 0;
            const std::array<uint8_t, 4> color = is_seen ? std::array<uint8_t, 4>{0, 0, 255, 255}
                                                         : std::array<uint8_t, 4>{0, 255, 0, 0};
            std::ranges::copy(color, &wide.pixels[(y * 30 + x) * 4]);
        }
    }
    const Image circle = cut_circle(wide, 5); // each pixel is one that is seen and one that isn't
    CHECK(pixel(circle, 2, 2) == std::array{0, 0, 255, 128});
    CHECK(pixel(circle, 1, 2) == std::array{0, 0, 255, 128});
}

TEST_CASE("a picture smaller than the circle comes out smooth")
{
    Image image = one_color(2, 2, {0, 0, 0, 255});
    for (const size_t right : {size_t{1}, size_t{3}}) {
        std::ranges::fill_n(&image.pixels[right * 4], 3, uint8_t{255});
    }
    const Image circle = cut_circle(image, 40);
    CHECK(pixel(circle, 5, 20)[0] == 0);
    CHECK(pixel(circle, 34, 20)[0] == 255);
    for (size_t x = 1; x < 40; ++x) {
        const int step = pixel(circle, x, 20)[0] - pixel(circle, x - 1, 20)[0];
        CHECK(step >= 0);
        CHECK(step <= 13);
    }
}

TEST_CASE("each account has its photo looked for once, and longer and longer after no answer")
{
    Internet internet;
    internet.web.is_offline = true;
    PhotoFinder finder(internet.web.api(), internet.get());
    const auto tries = [&] { return internet.web.sent("user.getInfo").size(); };

    CHECK_FALSE(look(finder, 100, "one"));
    CHECK_FALSE(look(finder, 159, "one"));
    CHECK(tries() == 1);
    CHECK_FALSE(look(finder, 160, "one"));
    CHECK_FALSE(look(finder, 399, "one"));
    CHECK(tries() == 2);

    internet.web.is_offline = false;
    const auto photo = look(finder, 400, "one");
    CHECK(photo);
    CHECK(look(finder, 100'000, "one") == photo);
    CHECK(tries() == 3);

    internet.web.images = json::array();
    CHECK_FALSE(look(finder, 100'001, "two"));
    CHECK_FALSE(look(finder, 200'000, "two"));
    CHECK(tries() == 4);
}

TEST_CASE("the photo of the account before never shows")
{
    Internet internet;
    PhotoFinder finder(internet.web.api(), internet.get());
    {
        const std::lock_guard hold(internet.mutex);
        CHECK_FALSE(look(finder, 0, "one"));
        CHECK(internet.web.sent("user.getInfo").size() == 1);
        internet.web.images = json::array(); // the next one has none
        CHECK_FALSE(look(finder, 1, "two")); // without waiting for the one that is stuck
        CHECK(internet.web.sent("user.getInfo").size() == 2);
    }
    CHECK_FALSE(look(finder, 2, "two"));
    CHECK(internet.answers == 1);
}
