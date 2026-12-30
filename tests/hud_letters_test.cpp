#include "hud_letters.hpp"

#include <doctest/doctest.h>

#include <cstring>

using namespace lastfm;

namespace {

// A font file with a single letter: an H that is a square, half as wide and as high as the font's size.
const std::vector<uint8_t> kSquareFont{
    0x47, 0x46, 0x58, 0x0A, 0x4A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1E, 0x01, 0x00, 0xFF, 0x12, 0x35,
    0x00, 0x00, 0x00, 0x01, 0x00, 0x84, 0x00, 0x09, 0x70, 0x72, 0x69, 0x63, 0x65, 0x64, 0x6F, 0x77,
    0x6E, 0x01, 0x00, 0x04, 0x00, 0x18, 0x00, 0x10, 0x16, 0x00, 0x00, 0x1B, 0x00, 0x1F, 0x82, 0x80,
    0x0F, 0x92, 0x80, 0x0F, 0x8D, 0x80, 0x0F, 0x9D, 0x80, 0x00, 0x00, 0x48, 0x00, 0x00, 0x40, 0x00,
    0x10, 0x00, 0x00, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00,
};

std::vector<uint8_t> fake_library(uint32_t size)
{
    std::vector<uint8_t> file(size, 0xAB);
    std::memcpy(file.data(), "GFX\x0B", 4);
    std::memcpy(file.data() + 4, &size, sizeof size);
    return file;
}

} // namespace

TEST_CASE("without a library there are no letters")
{
    CHECK(draw_letters({}, kMoneyLettering).letters.empty());
    CHECK(draw_letters(fake_library(600'000), kMoneyLettering).letters.empty());
}

TEST_CASE("a letter has its outline further down in the picture")
{
    const LetterSheet sheet = draw_letters(kSquareFont, kMoneyLettering);
    REQUIRE(sheet.letters.size() == 1);
    const Letter& letter = sheet.letters[0];
    CHECK(letter.code == 'H');
    CHECK(letter.advance == 32);
    CHECK(sheet.pixels.size() == size_t(sheet.width) * sheet.height * 4);

    // From the pen and the line the letter stands on, where the square goes from (0, -32) to (32, 0).
    const auto alpha = [&](int32_t x, int32_t y, uint32_t down) {
        const size_t row = letter.y + y - letter.top + down;
        return sheet.pixels[(row * sheet.width + letter.x + x - letter.left) * 4 + 3];
    };
    CHECK(alpha(0, -1, 0) == 255);
    CHECK(alpha(31, -32, 0) == 255);
    CHECK(alpha(-1, -1, 0) == 0);
    CHECK(alpha(32, -1, 0) == 0);
    CHECK(alpha(-3, -16, sheet.outline) == 255);
    CHECK(alpha(34, -16, sheet.outline) == 255);
    CHECK(alpha(16, 2, sheet.outline) == 255);
    CHECK(alpha(-4, -16, sheet.outline) == 0);
}

TEST_CASE("a letter without an outline takes no more room than it needs")
{
    const LetterSheet with = draw_letters(kSquareFont, kMoneyLettering);
    const LetterSheet without = draw_letters(kSquareFont, {"pricedown", 64, 0, false});
    REQUIRE(without.letters.size() == 1);
    CHECK(without.outline == 0);
    CHECK(without.height < with.outline);
    CHECK(without.pixels.size() == size_t(without.width) * without.height * 4);
    CHECK(without.letters[0].advance == 32);
    CHECK(without.letters[0].width == with.letters[0].width - 6);
    CHECK(without.letters[0].left == with.letters[0].left + 3);
}

TEST_CASE("Cyrillic is only drawn for who wants it")
{
    std::vector<uint8_t> font = kSquareFont;
    font[59] = 0x16; // the code of its letter, 0x0048, becomes 0x0416
    font[60] = 0x04;
    CHECK(draw_letters(font, kMoneyLettering).letters.empty());
    const LetterSheet sheet = draw_letters(font, {"pricedown", 64, 0, true});
    REQUIRE(sheet.letters.size() == 1);
    CHECK(sheet.letters[0].code == 0x416);
}
