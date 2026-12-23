#pragma once

#include <cstdint>
#include <vector>

// The letters the game writes its money with. The mod has no game files, so it draws them from the player's own copy.
namespace lastfm {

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

// Each letter in white, and `outline` rows further down the same letter fatter, to go behind it in black.
struct LetterSheet {
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t outline = 0;
    std::vector<uint8_t> pixels; // RGBA
    std::vector<Letter> letters;
};

// The game's font library. The game only opens it as it starts, but VISE keeps a copy in memory for its own menus.
// Empty when it isn't there. On Windows, holds back every thread that wants memory for as long as it searches, some 0.1 s.
std::vector<uint8_t> copy_font_library();

// Empty when the library isn't one we can read.
LetterSheet draw_letters(const std::vector<uint8_t>& font_library);

} // namespace lastfm
