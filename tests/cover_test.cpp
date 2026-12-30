#include "cover.hpp"

#include "crop.hpp"
#include "files.hpp"
#include "finder.hpp"
#include "png_file.hpp"
#include "temporary_folder.hpp"

#include <doctest/doctest.h>

#include <array>
#include <chrono>
#include <cstdlib>
#include <format>
#include <mutex>
#include <thread>
#include <vector>

using namespace lastfm;
namespace fs = std::filesystem;

namespace {

const std::string kHash = "0123456789abcdef0123456789abcdef";

std::string make_cover(uint8_t grey)
{
    std::vector<uint8_t> pixels(300 * 300 * 4, grey);
    for (size_t alpha = 3; alpha < pixels.size(); alpha += 4) {
        pixels[alpha] = 255;
    }
    return as_text(make_png(300, 300, pixels));
}

std::array<int, 4> pixel(const Image& image, size_t x, size_t y)
{
    const uint8_t* at = &image.pixels.at((y * image.width + x) * 4);
    return {at[0], at[1], at[2], at[3]};
}

struct Covers {
    TemporaryFolder temporary;
    fs::path folder = temporary.path / "covers";
    std::optional<Download> answer = Download{200, make_cover(90)};
    std::mutex mutex; // the server is stuck while a test has this
    std::vector<std::string> asked;

    GetPublic get()
    {
        return [this](const std::string& host, const std::string& path, size_t most) {
            const std::lock_guard lock(mutex);
            CHECK(most == kLongestAnswer);
            asked.push_back(host + path);
            return answer;
        };
    }
    fs::path file(const std::string& hash) const { return folder / (hash + ".png"); }

    // As in another launch of the game.
    std::optional<Cover> find(const std::string& hash = kHash) { return CoverStore(folder, get()).find(hash); }
    Finder<Cover> finder()
    {
        return Finder<Cover>([store = std::make_shared<CoverStore>(folder, get())](
                                 const std::string& hash) { return store->find(hash); });
    }
};

std::shared_ptr<const Cover> look(Finder<Cover>& finder, double clock, const std::string& hash)
{
    std::shared_ptr<const Cover> cover;
    for (int i = 0; i < 50 && !cover; ++i) {
        cover = finder.step(clock, hash);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return cover;
}

} // namespace

TEST_CASE("a cover is downloaded once, and then comes from the disk")
{
    Covers covers;
    for (int launch = 0; launch < 3; ++launch) {
        const auto cover = covers.find();
        REQUIRE(cover);
        CHECK(cover->hash == kHash);
        CHECK(cover->image.width == 300);
        CHECK(cover->image.height == 300);
        CHECK(pixel(cover->image, 150, 150) == std::array{90, 90, 90, 255});
        CHECK(pixel(cover->image, 0, 0)[3] == 0);
    }
    CHECK(covers.asked == std::vector{"lastfm-img.freetls.fastly.net/i/u/300x300/" + kHash + ".png"});
}

TEST_CASE("a broken file is downloaded again")
{
    Covers covers;
    const std::string whole = make_cover(90);
    size_t downloads = 0;
    for (const std::string& broken : {std::string(), std::string("no"), whole.substr(0, whole.size() / 2)}) {
        fs::create_directories(covers.folder);
        REQUIRE(write_file(covers.file(kHash), broken));
        const auto cover = covers.find();
        REQUIRE(cover);
        CHECK_FALSE(cover->is_empty());
        CHECK(covers.asked.size() == ++downloads);
        CHECK(read_file(covers.file(kHash)) == whole);
    }
}

TEST_CASE("only the 300 covers used last stay, and nothing else is deleted")
{
    Covers covers;
    fs::create_directories(covers.folder);
    const auto now = fs::file_time_type::clock::now();
    const auto add = [&](const std::string& name, int hours_ago) {
        REQUIRE(write_file(covers.folder / name, make_cover(1)));
        fs::last_write_time(covers.folder / name, now - std::chrono::hours(hours_ago));
    };
    const auto hash = [](int i) { return std::format("{:032x}", i); };
    for (int i = 1; i <= 299; ++i) {
        add(hash(i) + ".png", i);
    }
    const std::vector<fs::path> others{"notes.txt", "cover.png", hash(1) + ".jpg", hash(1).substr(1) + ".png",
        "A" + hash(1).substr(1) + ".png", fs::path(u8"\u97F3\u697D.png")};
    for (const fs::path& other : others) {
        fs::copy_file(covers.file(hash(1)), covers.folder / other);
        fs::last_write_time(covers.folder / other, now - std::chrono::hours(10'000));
    }

    CHECK(covers.find()); // the 300th
    CHECK(fs::exists(covers.file(hash(299))));
    CHECK(covers.find(hash(299))); // which makes it new again
    CHECK(covers.asked.size() == 1);
    CHECK(covers.find(hash(1000)));
    CHECK(fs::exists(covers.file(hash(299))));
    CHECK_FALSE(fs::exists(covers.file(hash(298))));
    CHECK(fs::exists(covers.file(hash(297))));

    add(hash(5) + ".png.part", 9'000); // of a crash
    CHECK(covers.find(hash(1001)));
    CHECK_FALSE(fs::exists(covers.folder / (hash(5) + ".png.part")));
    CHECK_FALSE(fs::exists(covers.file(hash(297))));
    CHECK(fs::exists(covers.file(hash(296))));
    for (const fs::path& other : others) {
        CHECK(fs::exists(covers.folder / other));
    }
}

TEST_CASE("a new cover stays even with 300 from when the clock was wrong")
{
    Covers covers;
    fs::create_directories(covers.folder);
    for (int i = 1; i <= 300; ++i) {
        const fs::path file = covers.file(std::format("{:032x}", i));
        REQUIRE(write_file(file, ""));
        fs::last_write_time(file, fs::file_time_type::clock::now() + std::chrono::hours(i));
    }
    CHECK(covers.find());
    CHECK(covers.find());
    CHECK(covers.asked.size() == 1);
}

TEST_CASE("one that can't be deleted doesn't keep the others")
{
    Covers covers;
    const auto add = [&](int i) {
        const fs::path file = covers.file(std::format("{:032x}", i));
        if (i == 301) {
            fs::create_directories(file / "not empty");
        } else {
            REQUIRE(write_file(file, ""));
        }
        fs::last_write_time(file, fs::file_time_type::clock::now() - std::chrono::hours(i));
    };
    fs::create_directories(covers.folder);
    for (int i = 1; i <= 301; ++i) {
        add(i);
    }
    CHECK(covers.find());
    CHECK(fs::exists(covers.file(std::format("{:032x}", 301))));
    CHECK_FALSE(fs::exists(covers.file(std::format("{:032x}", 300))));
    CHECK(fs::exists(covers.file(std::format("{:032x}", 299))));
}

TEST_CASE("a slow download doesn't hold a cover that is on the disk")
{
    Covers covers;
    const std::string kept = "00112233445566778899aabbccddeeff";
    REQUIRE(covers.find(kept));
    Finder<Cover> finder = covers.finder();
    {
        const std::lock_guard hold(covers.mutex);
        CHECK_FALSE(look(finder, 0, kHash));
        CHECK(look(finder, 1, kept));
    }
    CHECK(look(finder, 2, kHash));
    CHECK(covers.asked.size() == 2);
}

TEST_CASE("a cover shows even when it can't be kept")
{
    Covers covers;
    REQUIRE(write_file(covers.folder, "a file where the folder would be"));
    const auto cover = covers.find();
    REQUIRE(cover);
    CHECK_FALSE(cover->is_empty());
}

TEST_CASE("a cover without an answer is asked for again, longer and longer after")
{
    Covers covers;
    Finder<Cover> finder = covers.finder();
    covers.answer.reset();
    CHECK_FALSE(look(finder, 100, kHash));
    CHECK_FALSE(look(finder, 159, kHash));
    CHECK(covers.asked.size() == 1);
    covers.answer = Download{503, ""};
    CHECK_FALSE(look(finder, 160, kHash));
    CHECK_FALSE(look(finder, 399, kHash));
    CHECK(covers.asked.size() == 2);
    covers.answer = Download{429, ""};
    CHECK_FALSE(look(finder, 400, kHash));
    CHECK_FALSE(look(finder, 1299, kHash));
    CHECK(covers.asked.size() == 3);
    covers.answer = Download{200, make_cover(90)};
    CHECK(look(finder, 1300, kHash));
    CHECK(look(finder, 100'000, kHash));
    CHECK(covers.asked.size() == 4);
}

TEST_CASE("a cover that doesn't exist isn't asked for again, not even when its song comes back")
{
    Covers covers;
    Finder<Cover> finder = covers.finder();
    covers.answer = Download{404, "no"};
    CHECK_FALSE(look(finder, 0, kHash));
    CHECK_FALSE(look(finder, 100'000, kHash));
    CHECK_FALSE(look(finder, 100'001, ""));
    CHECK_FALSE(look(finder, 100'002, kHash));
    CHECK(covers.asked.size() == 1);
    CHECK_FALSE(fs::exists(covers.file(kHash)));
}

TEST_CASE("the cover of the song before never comes for the next, and isn't downloaded twice")
{
    Covers covers;
    Finder<Cover> finder = covers.finder();
    {
        const std::lock_guard hold(covers.mutex);
        CHECK_FALSE(look(finder, 0, kHash));
        CHECK_FALSE(look(finder, 1, "")); // a song without one
        CHECK_FALSE(look(finder, 2, kHash));
    }
    const auto cover = look(finder, 3, kHash);
    REQUIRE(cover);
    CHECK(cover->hash == kHash);
    CHECK(covers.asked.size() == 1);
    CHECK_FALSE(finder.step(4, ""));

    const std::string next = "00112233445566778899aabbccddeeff";
    CHECK_FALSE(finder.step(5, next));
    const auto cover_of_next = look(finder, 5, next); // and nothing is left asking when the test ends
    REQUIRE(cover_of_next);
    CHECK(cover_of_next->hash == next);
}

TEST_CASE("a cover has round corners, soft and without a darker edge")
{
    const Image image{300, 300, std::vector<uint8_t>(300 * 300 * 4, 255)};
    const Image cover = cut_rounded(image, 260, 20);
    REQUIRE(cover.width == 260);
    int soft = 0;
    for (size_t y = 0; y < 260; ++y) {
        for (size_t x = 0; x < 260; ++x) {
            const auto [red, green, blue, alpha] = pixel(cover, x, y);
            CHECK(std::array{red, green, blue} == std::array{255, 255, 255});
            CHECK(std::abs(alpha - pixel(cover, 259 - x, y)[3]) <= 1); // half of 255 may round either way
            CHECK(std::abs(alpha - pixel(cover, y, x)[3]) <= 1);
            soft += x < 20 && y < 20 && alpha > 0 && alpha < 255;
        }
    }
    CHECK(pixel(cover, 0, 0)[3] == 0);
    CHECK(pixel(cover, 4, 4)[3] == 0);
    CHECK(pixel(cover, 7, 7)[3] == 255);
    CHECK(pixel(cover, 20, 1)[3] == 255);
    CHECK(pixel(cover, 130, 1)[3] == 255);
    CHECK(soft > 20);
}
