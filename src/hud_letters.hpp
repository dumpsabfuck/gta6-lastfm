#pragma once

#include <cstdint>
#include <vector>

// The letters the game writes with. The mod has no game files, so it draws them from the player's own copy.
namespace lastfm {

// How the game writes something, on a screen 2160 high.
struct Lettering {
    const char* font;
    int32_t size;
    int32_t outline; // 0 when it has none
    bool has_cyrillic; // or the scripts use ours
};
constexpr Lettering kMoneyLettering{"pricedown", 64, 3, false};
constexpr Lettering kNoticeLettering{"gta_art_deco_regular", 52, 0, true};

struct Letter {
    uint32_t code = 0;
    int32_t x = 0; // in the picture
    int32_t y = 0;
    int32_t width = 0;
    int32_t height = 0;
    int32_t left = 0; // from the pen
    int32_t top = 0;  // from the line it stands on
    double advance = 0;
};

// Each letter in white. With an outline, the same letter is `outline` rows further down, fatter, to go behind it in black.
struct LetterSheet {
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t outline = 0;
    std::vector<uint8_t> pixels; // RGBA
    std::vector<Letter> letters;
};

// The game's font library, which the game opens again for us: it only keeps it open for a moment as it starts.
// Empty when it can't. Only from the game's own thread, and outside of VISE's calls: see `call_every_frame`.
std::vector<uint8_t> read_font_library(uint64_t image_base);

// Empty when the library isn't one we can read.
LetterSheet draw_letters(const std::vector<uint8_t>& font_library, const Lettering& lettering);

} // namespace lastfm
