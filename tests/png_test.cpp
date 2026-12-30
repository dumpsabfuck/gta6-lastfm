#include "png.hpp"

#include "png_file.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <iterator>
#include <random>

using namespace lastfm;

TEST_CASE("reads the mod's own picture")
{
    std::ifstream stream(LASTFM_HUD_PICTURE, std::ios::binary);
    std::vector<uint8_t> file{std::istreambuf_iterator<char>(stream), {}};
    const Image image = read_png(file);
    REQUIRE(image.width == 2048);
    REQUIRE(image.height == 1024);
    REQUIRE(image.pixels.size() == 2048 * 1024 * 4);

    uint32_t sum = 1; // the same as with Python's zlib
    for (const uint8_t value : image.pixels) {
        sum = sum * 31 + value;
    }
    CHECK(sum == 0xAF11C5E3);

    file.resize(file.size() / 2);
    CHECK(read_png(file).pixels.empty());
    CHECK(read_png({}).pixels.empty());
}

TEST_CASE("a picture that says it is too big isn't read")
{
    const std::vector<uint8_t> pixels(8 * 4 * 4, 7);
    CHECK(read_png(make_png(8, 4, pixels), 8).pixels == pixels);
    CHECK(read_png(make_png(8, 4, pixels), 7).pixels.empty());
    CHECK(read_png(make_png(4, 8, std::vector<uint8_t>(4 * 8 * 4)), 7).pixels.empty());
    CHECK(read_png(make_png(0xFFFFFFFF, 0xFFFFFFFF, pixels), 500).pixels.empty());
    CHECK(read_png(make_png(0, 4, {}), 500).pixels.empty());
    CHECK(read_png(make_png(500, 500, pixels), 500).pixels.empty()); // most of it isn't there
    CHECK(read_png(make_png(2, 2, pixels), 500).pixels.empty());     // or there is too much
}

TEST_CASE("a picture cut anywhere, or with anything inside, is only not read")
{
    const std::vector<uint8_t> file = make_png(8, 4, std::vector<uint8_t>(8 * 4 * 4, 7));
    for (size_t size = 0; size < file.size() - 16; ++size) { // the last ones are the checksum and the end
        CHECK(read_png({file.begin(), file.begin() + static_cast<ptrdiff_t>(size)}).pixels.empty());
    }

    std::mt19937 random(1);
    for (int i = 0; i < 20'000; ++i) {
        std::vector<uint8_t> packed(2 + random() % 200);
        for (uint8_t& value : packed) {
            value = static_cast<uint8_t>(random());
        }
        const Image image = read_png(wrap_png(8, 4, packed), 8);
        CHECK((image.pixels.empty() || image.pixels.size() == 8 * 4 * 4));

        std::vector<uint8_t> changed = file;
        changed[random() % changed.size()] = static_cast<uint8_t>(random());
        const Image other = read_png(changed, 64);
        CHECK(other.pixels.size() == size_t{other.width} * other.height * 4);
    }
}
