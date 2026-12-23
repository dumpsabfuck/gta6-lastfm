#include "png.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <iterator>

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
