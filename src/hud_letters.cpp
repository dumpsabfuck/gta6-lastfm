#include "hud_letters.hpp"

#include <vise/swf_raster.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

namespace lastfm {

namespace {

constexpr int32_t kSmooth = 4; // everything is drawn this many times bigger
constexpr int32_t kSheetWidth = 2048;

// Coverage, from 0 to 255.
struct Mask {
    int32_t width = 0;
    int32_t height = 0;
    std::vector<uint8_t> pixels;

    Mask(int32_t w, int32_t h) : width(w), height(h), pixels(size_t(w) * h) {}
    uint8_t& at(int32_t x, int32_t y) { return pixels[size_t(y) * width + x]; }
    uint8_t at(int32_t x, int32_t y) const { return pixels[size_t(y) * width + x]; }
};

std::vector<uint32_t> wanted_codes(bool has_cyrillic)
{
    std::vector<uint32_t> codes;
    for (uint32_t code = 0x20; code < 0x180; ++code) { // Latin letters, with and without accents
        codes.push_back(code);
    }
    for (uint32_t code = 0x400; has_cyrillic && code < 0x460; ++code) {
        codes.push_back(code);
    }
    codes.insert(codes.end(), {0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2026});
    return codes;
}

int32_t floor_divide(int32_t value, int32_t by)
{
    return static_cast<int32_t>(std::floor(static_cast<double>(value) / by));
}

Mask shrink(const Mask& big)
{
    Mask small(big.width / kSmooth, big.height / kSmooth);
    for (int32_t y = 0; y < small.height; ++y) {
        for (int32_t x = 0; x < small.width; ++x) {
            int32_t sum = 0;
            for (int32_t i = 0; i < kSmooth * kSmooth; ++i) {
                sum += big.at(x * kSmooth + i % kSmooth, y * kSmooth + i / kSmooth);
            }
            small.at(x, y) = static_cast<uint8_t>(sum / (kSmooth * kSmooth));
        }
    }
    return small;
}

// The letter's edge, moved out by the outline. `letter` has that much room around it.
Mask fatten(const Mask& letter, int32_t outline)
{
    constexpr int kSteps = 48;
    const int32_t reach = outline * kSmooth;

    Mask fat = letter;
    for (int step = 0; step < kSteps; ++step) {
        const double angle = 2 * std::numbers::pi * step / kSteps;
        const auto dx = static_cast<int32_t>(std::lround(reach * std::cos(angle)));
        const auto dy = static_cast<int32_t>(std::lround(reach * std::sin(angle)));
        for (int32_t y = std::max(0, dy); y < std::min(fat.height, fat.height + dy); ++y) {
            for (int32_t x = std::max(0, dx); x < std::min(fat.width, fat.width + dx); ++x) {
                fat.at(x, y) = std::max(fat.at(x, y), letter.at(x - dx, y - dy));
            }
        }
    }
    return fat;
}

void paint(LetterSheet& sheet, const Mask& mask, int32_t left, int32_t top)
{
    for (int32_t y = 0; y < mask.height; ++y) {
        for (int32_t x = 0; x < mask.width; ++x) {
            sheet.pixels[(size_t(top + y) * sheet.width + left + x) * 4 + 3] = mask.at(x, y);
        }
    }
}

} // namespace

LetterSheet draw_letters(const std::vector<uint8_t>& font_library, const Lettering& lettering)
{
    vise::swf::FontRaster font;
    std::string problem;
    if (!vise::swf::rasterize_font(font_library, lettering.font, lettering.size * kSmooth,
            wanted_codes(lettering.has_cyrillic), font, problem) ||
        font.glyphs.empty()) {
        return {};
    }

    const int32_t outline = lettering.outline;
    LetterSheet sheet;
    sheet.width = kSheetWidth;
    std::vector<Mask> masks;
    int32_t x = 0;
    int32_t y = 0;
    // All of the same height, with room for the outline, in whole pixels.
    const int32_t glyph_top = -font.ascent - vise::swf::kPad;
    const int32_t top = floor_divide(glyph_top, kSmooth) - outline;
    const int32_t bottom = -floor_divide(-(glyph_top + font.glyphs.front().h), kSmooth) + outline;
    const int32_t height = bottom - top;
    for (const vise::swf::GlyphBitmap& glyph : font.glyphs) {
        const int32_t left = floor_divide(glyph.xoff, kSmooth) - outline;
        const int32_t right = -floor_divide(-(glyph.xoff + glyph.w), kSmooth) + outline;
        const int32_t width = right - left;

        Mask& mask = masks.emplace_back(width * kSmooth, height * kSmooth);
        for (int32_t from = 0; from < glyph.h; ++from) {
            std::copy_n(&glyph.alpha[size_t(from) * glyph.w], glyph.w,
                &mask.at(glyph.xoff - left * kSmooth, glyph_top + from - top * kSmooth));
        }

        if (x + width > kSheetWidth) {
            x = 0;
            y += height + 1;
        }
        sheet.letters.push_back(
            {glyph.code, x, y, width, height, left, top, static_cast<double>(glyph.advance) / kSmooth});
        x += width + 1;
    }

    sheet.height = y + height + 1;
    if (outline > 0) {
        sheet.outline = sheet.height;
        sheet.height *= 2;
    }
    sheet.pixels.assign(size_t(sheet.width) * sheet.height * 4, 255);
    for (size_t alpha = 3; alpha < sheet.pixels.size(); alpha += 4) {
        sheet.pixels[alpha] = 0;
    }
    for (size_t i = 0; i < masks.size(); ++i) {
        const Letter& letter = sheet.letters[i];
        paint(sheet, shrink(masks[i]), letter.x, letter.y);
        if (outline > 0) {
            paint(sheet, shrink(fatten(masks[i], outline)), letter.x, letter.y + static_cast<int32_t>(sheet.outline));
        }
    }
    return sheet;
}

} // namespace lastfm
